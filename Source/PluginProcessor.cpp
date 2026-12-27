#include "PluginProcessor.h"
#if ! SLAB_HEADLESS_TESTS
#include "PluginEditor.h"
#endif
#include "Dsp/DspMath.h"

#include <cmath>

namespace
{
float staggerBeatsFromIndex (int index)
{
    switch (index)
    {
        case 0: return 0.25f;
        case 1: return 0.5f;
        case 2: return 1.0f;
        case 3: return 2.0f;
        default: return 1.0f;
    }
}
}

SlabScrewProcessor::SlabScrewProcessor()
    : AudioProcessor (BusesProperties()
                          .withInput ("Input", juce::AudioChannelSet::stereo(), true)
                          .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      Thread ("SlabScrewAnalyzer"),
      apvts (*this, nullptr, "PARAMS", slab::createParameterLayout())
{
    formats_.registerBasicFormats();
    openProperties();

    const char* listened[] = {
        slab::ParamIDs::stopA, slab::ParamIDs::stopB, slab::ParamIDs::startA, slab::ParamIDs::startB,
        slab::ParamIDs::masterStop, slab::ParamIDs::masterStart,
        slab::ParamIDs::syncA, slab::ParamIDs::syncB,
        slab::ParamIDs::chop18, slab::ParamIDs::chop14, slab::ParamIDs::chop12, slab::ParamIDs::chopBar
    };
    for (auto* id : listened)
        apvts.addParameterListener (id, this);

    compareSlots_[0] = apvts.copyState();
    compareSlots_[1] = apvts.copyState();
    startThread (juce::Thread::Priority::low);
}

SlabScrewProcessor::~SlabScrewProcessor()
{
    stopThread (2000);
}

void SlabScrewProcessor::openProperties()
{
    try
    {
        juce::PropertiesFile::Options options;
        options.applicationName = "SlabScrew";
        options.filenameSuffix = ".settings";
        options.folderName = "Slab Audio";
        options.osxLibrarySubFolder = "Application Support";
        options.commonToAllUsers = false;
        options.storageFormat = juce::PropertiesFile::storeAsXML;
        props_ = std::make_unique<juce::PropertiesFile> (options);
    }
    catch (...)
    {
        props_.reset();
    }
}

void SlabScrewProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    sampleRate_ = sampleRate;
    for (auto& d : decks_)
        d.prepare (sampleRate, samplesPerBlock);
    mixer_.prepare (sampleRate);
    reverb_.prepare (sampleRate, samplesPerBlock);
    delay_.prepare (sampleRate, samplesPerBlock);
    beatRepeat_.prepare (sampleRate, samplesPerBlock);
    for (auto& a : analyzers_)
        a.prepare (sampleRate);

    deckBuf_[0].setSize (2, samplesPerBlock);
    deckBuf_[1].setSize (2, samplesPerBlock);
    dryCopy_.setSize (2, samplesPerBlock);
    prepared_ = true;
}

void SlabScrewProcessor::releaseResources()
{
    prepared_ = false;
}

bool SlabScrewProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto& in = layouts.getMainInputChannelSet();
    const auto& out = layouts.getMainOutputChannelSet();
    if (in != out)
        return false;
    return in == juce::AudioChannelSet::mono() || in == juce::AudioChannelSet::stereo();
}

float SlabScrewProcessor::raw (const char* id) const
{
    if (auto* v = apvts.getRawParameterValue (id))
        return v->load();
    return 0.0f;
}

bool SlabScrewProcessor::rawBool (const char* id) const
{
    return raw (id) >= 0.5f;
}

int SlabScrewProcessor::rawChoice (const char* id) const
{
    return static_cast<int> (std::lround (raw (id)));
}

void SlabScrewProcessor::setFloatParam (const char* id, float value)
{
    if (auto* p = apvts.getParameter (id))
        p->setValueNotifyingHost (p->convertTo0to1 (value));
}

void SlabScrewProcessor::pullParams()
{
    const bool liveGlobal = rawBool (slab::ParamIDs::liveMode);
    const float brake = raw (slab::ParamIDs::brakeTime);

    auto fill = [&] (int deck, const char* pitch, const char* screw, const char* warmth,
                     const char* play, const char* rev, const char* fileMode)
    {
        auto& t = transports_[deck];
        t.pitchPercent = raw (pitch);
        t.screw = rawBool (screw);
        t.warmth = raw (warmth);
        t.playing = rawBool (play);
        t.reversing = rawBool (rev);
        t.brakeTimeMs = brake;
        t.braking = decks_[deck].brakeEnvelope() < 0.999f && ! rawBool (play) ? false : t.braking;
        decks_[deck].setMode ((liveGlobal && ! rawBool (fileMode)) ? slab::DeckMode::Live : slab::DeckMode::File);
        decks_[deck].setReverse (t.reversing);
        if (t.playing)
            decks_[deck].play();
    };

    fill (0, slab::ParamIDs::pitchA, slab::ParamIDs::screwA, slab::ParamIDs::warmthA,
          slab::ParamIDs::playA, slab::ParamIDs::reverseA, slab::ParamIDs::fileModeA);
    fill (1, slab::ParamIDs::pitchB, slab::ParamIDs::screwB, slab::ParamIDs::warmthB,
          slab::ParamIDs::playB, slab::ParamIDs::reverseB, slab::ParamIDs::fileModeB);

    slab::ChannelStripParams a, b;
    a.gainDb = raw (slab::ParamIDs::gainA);
    a.eqLowDb = raw (slab::ParamIDs::eqLowA);
    a.eqMidDb = raw (slab::ParamIDs::eqMidA);
    a.eqHighDb = raw (slab::ParamIDs::eqHighA);
    a.filter = raw (slab::ParamIDs::filterA);
    a.volume = raw (slab::ParamIDs::volumeA);
    b.gainDb = raw (slab::ParamIDs::gainB);
    b.eqLowDb = raw (slab::ParamIDs::eqLowB);
    b.eqMidDb = raw (slab::ParamIDs::eqMidB);
    b.eqHighDb = raw (slab::ParamIDs::eqHighB);
    b.filter = raw (slab::ParamIDs::filterB);
    b.volume = raw (slab::ParamIDs::volumeB);

    // XY pad performance offsets
    const float xyX = raw (slab::ParamIDs::xyX);
    const float xyY = raw (slab::ParamIDs::xyY);
    const int xyMode = rawChoice (slab::ParamIDs::xyMode);
    const bool xyActive = rawBool (slab::ParamIDs::xyHold)
                          || std::fabs (xyX - 0.5f) > 0.02f
                          || std::fabs (xyY - 0.5f) > 0.02f;
    float reverbMix = raw (slab::ParamIDs::reverbMix);
    float delayMix = raw (slab::ParamIDs::delayMix);
    if (xyActive)
    {
        const float bipolarX = (xyX - 0.5f) * 2.0f;
        if (xyMode == 0) // FILTER + REVERB
        {
            a.filter = slab::clamp (a.filter + bipolarX, -1.0f, 1.0f);
            b.filter = slab::clamp (b.filter + bipolarX, -1.0f, 1.0f);
            reverbMix = slab::clamp (xyY, 0.0f, 1.0f);
        }
        else if (xyMode == 1) // FILTER + DELAY
        {
            a.filter = slab::clamp (a.filter + bipolarX, -1.0f, 1.0f);
            b.filter = slab::clamp (b.filter + bipolarX, -1.0f, 1.0f);
            delayMix = slab::clamp (xyY, 0.0f, 1.0f);
        }
        else if (xyMode == 2) // REVERB + DELAY
        {
            reverbMix = slab::clamp (xyX, 0.0f, 1.0f);
            delayMix = slab::clamp (xyY, 0.0f, 1.0f);
        }
        else // SCREW + FILTER
        {
            const float screwAmt = slab::lerp (0.0f, -18.0f, 1.0f - xyY);
            transports_[0].pitchPercent = screwAmt;
            transports_[1].pitchPercent = screwAmt;
            a.filter = bipolarX;
            b.filter = bipolarX;
        }
    }

    mixer_.setChannel (0, a);
    mixer_.setChannel (1, b);
    mixer_.setCrossfader (raw (slab::ParamIDs::crossfader),
                          rawChoice (slab::ParamIDs::xfCurve) == 0 ? slab::CrossfadeCurve::Sharp
                                                                   : slab::CrossfadeCurve::Smooth);
    mixer_.setChop (rawBool (slab::ParamIDs::chopA), rawBool (slab::ParamIDs::chopB));
    mixer_.setMaster (raw (slab::ParamIDs::masterGain), raw (slab::ParamIDs::dryWet));

    const bool revOn = rawBool (slab::ParamIDs::reverbOn) || (xyActive && (xyMode == 0 || xyMode == 2));
    const bool delOn = rawBool (slab::ParamIDs::delayOn) || (xyActive && (xyMode == 1 || xyMode == 2));
    reverb_.setParams (reverbMix, raw (slab::ParamIDs::reverbDecay), raw (slab::ParamIDs::reverbTone), revOn);

    const float bpm = hostBpm_.load();
    const float delayMs = slab::ThrowDelay::divisionToMs (rawChoice (slab::ParamIDs::delayTime), bpm);
    delay_.setParams (delayMix, raw (slab::ParamIDs::delayFeedback), raw (slab::ParamIDs::delayFilter), delayMs, delOn);
    beatRepeat_.setTempo (bpm);
}

void SlabScrewProcessor::handleTransportTriggers()
{
    auto edge = [] (std::atomic<bool>& last, bool now) -> bool
    {
        const bool prev = last.exchange (now);
        return now && ! prev;
    };

    if (edge (lastStop_[0], rawBool (slab::ParamIDs::stopA)))
        decks_[0].stopBrake();
    if (edge (lastStop_[1], rawBool (slab::ParamIDs::stopB)))
        decks_[1].stopBrake();
    if (edge (lastStart_[0], rawBool (slab::ParamIDs::startA)))
        decks_[0].startSpin();
    if (edge (lastStart_[1], rawBool (slab::ParamIDs::startB)))
        decks_[1].startSpin();
    if (edge (lastMasterStop_, rawBool (slab::ParamIDs::masterStop)))
    {
        decks_[0].stopBrake();
        decks_[1].stopBrake();
    }
    if (edge (lastMasterStart_, rawBool (slab::ParamIDs::masterStart)))
    {
        decks_[0].startSpin();
        decks_[1].startSpin();
    }

    const bool latch = rawBool (slab::ParamIDs::latchPads);
    const char* pads[4] = { slab::ParamIDs::chop18, slab::ParamIDs::chop14, slab::ParamIDs::chop12, slab::ParamIDs::chopBar };
    for (int i = 0; i < 4; ++i)
    {
        const bool now = rawBool (pads[i]);
        const bool prev = lastChop_[i].exchange (now);
        if (now && ! prev)
            beatRepeat_.trigger (i, latch);
        else if (! now && prev)
            beatRepeat_.release (i);
    }
}

void SlabScrewProcessor::applySyncLogic()
{
    auto effective = [&] (int deck) -> float
    {
        const auto a = deckAnalysis (deck);
        const float pitch = transports_[deck].screw ? slab::screwPitchPercent() : transports_[deck].pitchPercent;
        const float bpm = a.bpm > 1.0f ? a.bpm : hostBpm_.load();
        return slab::effectiveBpm (bpm, pitch);
    };

    auto edge = [] (std::atomic<bool>& last, bool now) -> bool
    {
        const bool prev = last.exchange (now);
        return now && ! prev;
    };

    if (edge (lastSync_[0], rawBool (slab::ParamIDs::syncA)))
    {
        const float target = effective (1);
        const auto src = deckAnalysis (0);
        const float srcBpm = src.bpm > 1.0f ? src.bpm : hostBpm_.load();
        setFloatParam (slab::ParamIDs::pitchA, slab::bpmMatchPitchPercent (srcBpm, target));
        if (auto* s = apvts.getParameter (slab::ParamIDs::screwA))
            s->setValueNotifyingHost (0.0f);
    }
    if (edge (lastSync_[1], rawBool (slab::ParamIDs::syncB)))
    {
        const float target = effective (0);
        const auto src = deckAnalysis (1);
        const float srcBpm = src.bpm > 1.0f ? src.bpm : hostBpm_.load();
        setFloatParam (slab::ParamIDs::pitchB, slab::bpmMatchPitchPercent (srcBpm, target));
        if (auto* s = apvts.getParameter (slab::ParamIDs::screwB))
            s->setValueNotifyingHost (0.0f);
    }

    auto hostLock = [&] (int deck, const char* hostId, const char* halfId, const char* pitchId, const char* screwId)
    {
        if (! rawBool (hostId))
            return;
        const auto src = deckAnalysis (deck);
        const float srcBpm = src.bpm > 1.0f ? src.bpm : hostBpm_.load();
        float target = hostBpm_.load();
        if (rawBool (halfId))
            target *= 0.5f;
        setFloatParam (pitchId, slab::bpmMatchPitchPercent (srcBpm, target));
        if (auto* s = apvts.getParameter (screwId))
            s->setValueNotifyingHost (0.0f);
    };

    hostLock (0, slab::ParamIDs::hostSyncA, slab::ParamIDs::hostHalfA, slab::ParamIDs::pitchA, slab::ParamIDs::screwA);
    hostLock (1, slab::ParamIDs::hostSyncB, slab::ParamIDs::hostHalfB, slab::ParamIDs::pitchB, slab::ParamIDs::screwB);
}

void SlabScrewProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ignoreUnused (midi);
    juce::ScopedNoDenormals noDenormals;

    const int numSamples = buffer.getNumSamples();
    const int numCh = buffer.getNumChannels();
    if (numSamples <= 0)
        return;

    if (auto* playHead = getPlayHead())
    {
        if (auto pos = playHead->getPosition())
        {
            if (auto bpm = pos->getBpm())
                if (*bpm > 1.0)
                    hostBpm_.store (static_cast<float> (*bpm));
        }
    }

    if (rawBool (slab::ParamIDs::bypass))
    {
        for (int ch = 0; ch < numCh; ++ch)
            for (int i = 0; i < numSamples; ++i)
                buffer.setSample (ch, i, slab::sanitize (buffer.getSample (ch, i)));
        return;
    }

    if (! prepared_)
        prepareToPlay (sampleRate_, numSamples);

    if (deckBuf_[0].getNumSamples() < numSamples)
    {
        deckBuf_[0].setSize (2, numSamples, false, false, true);
        deckBuf_[1].setSize (2, numSamples, false, false, true);
        dryCopy_.setSize (2, numSamples, false, false, true);
    }

    dryCopy_.clear();
    for (int ch = 0; ch < 2; ++ch)
    {
        const int src = std::min (ch, std::max (0, numCh - 1));
        dryCopy_.copyFrom (ch, 0, buffer, src, 0, numSamples);
    }

    pullParams();
    handleTransportTriggers();
    applySyncLogic();

    decks_[0].writeLive (dryCopy_);
    decks_[1].writeLive (dryCopy_);
    analyzers_[0].pushLiveAudio (dryCopy_.getReadPointer (0), dryCopy_.getReadPointer (1), numSamples);
    analyzers_[1].pushLiveAudio (dryCopy_.getReadPointer (0), dryCopy_.getReadPointer (1), numSamples);

    const int stagger = slab::staggerSamples (staggerBeatsFromIndex (rawChoice (slab::ParamIDs::stagger)),
                                              hostBpm_.load(), sampleRate_);

    for (int d = 0; d < 2; ++d)
    {
        if (decks_[d].mode() == slab::DeckMode::File && decks_[d].hasFile())
            decks_[d].processFile (deckBuf_[d], numSamples, transports_[d]);
        else
            decks_[d].processLive (deckBuf_[d], numSamples, transports_[d], d == 1 ? stagger : 64);
    }

    juce::AudioBuffer<float> out (2, numSamples);
    mixer_.process (deckBuf_[0], deckBuf_[1], dryCopy_, out);
    beatRepeat_.process (out);
    reverb_.process (out);
    delay_.process (out);

    for (int ch = 0; ch < numCh; ++ch)
    {
        const int src = std::min (ch, 1);
        for (int i = 0; i < numSamples; ++i)
            buffer.setSample (ch, i, slab::sanitize (out.getSample (src, i)));
    }

    meters_[0].store (mixer_.peakA_L());
    meters_[1].store (mixer_.peakA_R());
    meters_[2].store (mixer_.peakB_L());
    meters_[3].store (mixer_.peakB_R());
    meters_[4].store (mixer_.masterPeakL());
    meters_[5].store (mixer_.masterPeakR());

    liveAnalysisCountdown_.fetch_add (numSamples);
}

void SlabScrewProcessor::run()
{
    while (! threadShouldExit())
    {
        for (int d = 0; d < 2; ++d)
        {
            if (fileAnalysisPending_[d].exchange (false))
            {
                auto result = analyzers_[d].analyzeBuffer (decks_[d].fileBuffer(), decks_[d].fileSampleRate());
                const juce::ScopedLock sl (analysisLock_);
                analysis_[d] = result;
            }
        }

        if (liveAnalysisCountdown_.load() > static_cast<int> (sampleRate_ * 0.75))
        {
            liveAnalysisCountdown_.store (0);
            for (int d = 0; d < 2; ++d)
            {
                if (decks_[d].mode() == slab::DeckMode::Live || ! decks_[d].hasFile())
                {
                    auto result = analyzers_[d].analyzeLive();
                    if (rawBool (d == 0 ? slab::ParamIDs::hostSyncA : slab::ParamIDs::hostSyncB) == false)
                    {
                        const juce::ScopedLock sl (analysisLock_);
                        if (result.bpm > 1.0f || result.keyIndex >= 0)
                            analysis_[d] = result;
                    }
                    else
                    {
                        const juce::ScopedLock sl (analysisLock_);
                        analysis_[d].bpm = hostBpm_.load();
                        if (result.keyIndex >= 0)
                        {
                            analysis_[d].keyIndex = result.keyIndex;
                            analysis_[d].minor = result.minor;
                            analysis_[d].keyName = result.keyName;
                            analysis_[d].camelot = result.camelot;
                        }
                    }
                }
            }
        }

        wait (80);
    }
}

void SlabScrewProcessor::parameterChanged (const juce::String&, float)
{
}

bool SlabScrewProcessor::loadFileForDeck (int deck, const juce::File& file)
{
    if (deck < 0 || deck > 1 || ! file.existsAsFile())
        return false;

    std::unique_ptr<juce::AudioFormatReader> reader (formats_.createReaderFor (file));
    if (reader == nullptr)
        return false;

    const int n = static_cast<int> (std::min<juce::int64> (reader->lengthInSamples, static_cast<juce::int64> (reader->sampleRate * 60.0 * 12.0)));
    juce::AudioBuffer<float> buf (static_cast<int> (reader->numChannels), n);
    reader->read (&buf, 0, n, 0, true, true);
    decks_[deck].loadFileBuffer (std::move (buf), reader->sampleRate);
    decks_[deck].setMode (slab::DeckMode::File);
    fileNames_[deck] = file.getFileName();
    loadedFiles_[deck] = file;
    fileAnalysisPending_[deck].store (true);

    const char* fileMode = deck == 0 ? slab::ParamIDs::fileModeA : slab::ParamIDs::fileModeB;
    if (auto* p = apvts.getParameter (fileMode))
        p->setValueNotifyingHost (1.0f);

    return true;
}

juce::String SlabScrewProcessor::loadedFileName (int deck) const
{
    return deck >= 0 && deck < 2 ? fileNames_[deck] : juce::String();
}

bool SlabScrewProcessor::deckHasFile (int deck) const
{
    return deck >= 0 && deck < 2 && decks_[deck].hasFile();
}

void SlabScrewProcessor::cueDeck (int deck)
{
    if (deck >= 0 && deck < 2)
        decks_[deck].cue();
}

void SlabScrewProcessor::seekDeck (int deck, float pos01)
{
    if (deck >= 0 && deck < 2)
        decks_[deck].seekNormalized (pos01);
}

void SlabScrewProcessor::scratchDeck (int deck, float deltaNormalized)
{
    if (deck >= 0 && deck < 2)
        decks_[deck].applyScratch (deltaNormalized);
}

float SlabScrewProcessor::deckPlayhead (int deck) const
{
    return deck >= 0 && deck < 2 ? decks_[deck].playheadNormalized() : 0.0f;
}

float SlabScrewProcessor::deckSpeed (int deck) const
{
    return deck >= 0 && deck < 2 ? decks_[deck].currentSpeed() : 1.0f;
}

float SlabScrewProcessor::deckBrake (int deck) const
{
    return deck >= 0 && deck < 2 ? decks_[deck].brakeEnvelope() : 1.0f;
}

void SlabScrewProcessor::copyDeckWaveform (int deck, float* dest, int numPoints) const
{
    if (deck < 0 || deck > 1)
        return;
    if (decks_[deck].mode() == slab::DeckMode::File && decks_[deck].hasFile())
        decks_[deck].copyFileWaveform (dest, numPoints);
    else
        decks_[deck].copyLiveWaveform (dest, numPoints);
}

slab::AnalysisResult SlabScrewProcessor::deckAnalysis (int deck) const
{
    const juce::ScopedLock sl (analysisLock_);
    auto result = (deck >= 0 && deck < 2) ? analysis_[deck] : slab::AnalysisResult{};
    if (result.bpm < 1.0f)
        result.bpm = hostBpm_.load();
    const float pitch = deck == 0
                            ? (rawBool (slab::ParamIDs::screwA) ? slab::screwPitchPercent() : raw (slab::ParamIDs::pitchA))
                            : (rawBool (slab::ParamIDs::screwB) ? slab::screwPitchPercent() : raw (slab::ParamIDs::pitchB));
    return slab::TrackAnalyzer::pitchedResult (result, pitch);
}

float SlabScrewProcessor::deckMeter (int deck, int channel) const
{
    const int idx = deck * 2 + (channel > 0 ? 1 : 0);
    return meters_[idx].load();
}

float SlabScrewProcessor::masterMeter (int channel) const
{
    return meters_[4 + (channel > 0 ? 1 : 0)].load();
}

void SlabScrewProcessor::storeCompareSlot (int slot)
{
    if (slot == 0 || slot == 1)
        compareSlots_[slot] = apvts.copyState();
}

void SlabScrewProcessor::recallCompareSlot (int slot)
{
    if ((slot == 0 || slot == 1) && compareSlots_[slot].isValid())
        apvts.replaceState (compareSlots_[slot].createCopy());
}

void SlabScrewProcessor::copyCompareSlot (int from, int to)
{
    if ((from == 0 || from == 1) && (to == 0 || to == 1))
        compareSlots_[to] = compareSlots_[from].createCopy();
}

float SlabScrewProcessor::loadUiScale() const
{
    float scale = 0.75f;
    if (auto ui = apvts.state.getChildWithName ("UI"); ui.isValid())
        scale = static_cast<float> (ui.getProperty ("scale", 0.75));
    try
    {
        if (props_ != nullptr)
            scale = static_cast<float> (props_->getDoubleValue ("uiScale", scale));
    }
    catch (...) {}
    return juce::jlimit (0.60f, 1.25f, scale);
}

void SlabScrewProcessor::saveUiScale (float scale)
{
    scale = juce::jlimit (0.60f, 1.25f, scale);
    auto ui = apvts.state.getOrCreateChildWithName ("UI", nullptr);
    ui.setProperty ("scale", scale, nullptr);
    try
    {
        if (props_ != nullptr)
        {
            props_->setValue ("uiScale", scale);
            props_->saveIfNeeded();
        }
    }
    catch (...) {}
}

void SlabScrewProcessor::setCurrentProgram (int index)
{
    currentProgram_ = juce::jlimit (0, 5, index);
    slab::applyPreset (apvts, currentProgram_);
}

const juce::String SlabScrewProcessor::getProgramName (int index)
{
    int count = 0;
    const auto* p = slab::factoryPresets (count);
    if (index >= 0 && index < count)
        return p[index].name;
    return {};
}

void SlabScrewProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    auto ui = state.getOrCreateChildWithName ("UI", nullptr);
    ui.setProperty ("scale", loadUiScale(), nullptr);
    ui.setProperty ("fileA", loadedFiles_[0].getFullPathName(), nullptr);
    ui.setProperty ("fileB", loadedFiles_[1].getFullPathName(), nullptr);
    if (auto xml = state.createXml())
        copyXmlToBinary (*xml, destData);
}

void SlabScrewProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    if (auto xml = getXmlFromBinary (data, sizeInBytes))
    {
        auto tree = juce::ValueTree::fromXml (*xml);
        if (tree.isValid())
        {
            apvts.replaceState (tree);
            if (auto ui = tree.getChildWithName ("UI"); ui.isValid())
            {
                const auto a = ui.getProperty ("fileA").toString();
                const auto b = ui.getProperty ("fileB").toString();
                if (a.isNotEmpty())
                    loadFileForDeck (0, juce::File (a));
                if (b.isNotEmpty())
                    loadFileForDeck (1, juce::File (b));
            }
        }
    }
}

juce::AudioProcessorEditor* SlabScrewProcessor::createEditor()
{
#if SLAB_HEADLESS_TESTS
    return nullptr;
#else
    return new SlabScrewEditor (*this);
#endif
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new SlabScrewProcessor();
}
