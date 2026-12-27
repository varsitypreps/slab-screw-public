#include "Parameters.h"

namespace slab
{
namespace
{
std::unique_ptr<juce::AudioParameterFloat> pf (const char* id, const char* name,
                                               float min, float max, float def,
                                               float step = 0.0f, const char* suffix = "")
{
    juce::NormalisableRange<float> range (min, max, step);
    return std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { id, 1 }, name, range, def,
        juce::AudioParameterFloatAttributes().withLabel (suffix));
}

std::unique_ptr<juce::AudioParameterBool> pb (const char* id, const char* name, bool def)
{
    return std::make_unique<juce::AudioParameterBool> (juce::ParameterID { id, 1 }, name, def);
}

std::unique_ptr<juce::AudioParameterChoice> pc (const char* id, const char* name,
                                                juce::StringArray choices, int def)
{
    return std::make_unique<juce::AudioParameterChoice> (juce::ParameterID { id, 1 }, name, choices, def);
}
} // namespace

juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout()
{
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> p;

    p.push_back (pb (ParamIDs::bypass, "Bypass", false));
    p.push_back (pf (ParamIDs::dryWet, "Dry/Wet", 0.0f, 1.0f, 1.0f));
    p.push_back (pf (ParamIDs::masterGain, "Master", 0.0f, 1.5f, 1.0f));
    p.push_back (pf (ParamIDs::crossfader, "Crossfader", 0.0f, 1.0f, 0.0f));
    p.push_back (pc (ParamIDs::xfCurve, "XF Curve", { "SHARP", "SMOOTH" }, 0));
    p.push_back (pb (ParamIDs::chopA, "Chop A", false));
    p.push_back (pb (ParamIDs::chopB, "Chop B", false));
    p.push_back (pb (ParamIDs::masterStop, "Master Stop", false));
    p.push_back (pb (ParamIDs::masterStart, "Master Start", false));
    p.push_back (pf (ParamIDs::brakeTime, "Brake Time", 80.0f, 2500.0f, 420.0f, 1.0f, "ms"));
    p.push_back (pb (ParamIDs::liveMode, "Live Mode", true));
    p.push_back (pc (ParamIDs::stagger, "Deck B Stagger", { "1/4", "1/2", "1", "2" }, 2));
    p.push_back (pf (ParamIDs::xyX, "XY X", 0.0f, 1.0f, 0.5f));
    p.push_back (pf (ParamIDs::xyY, "XY Y", 0.0f, 1.0f, 0.5f));
    p.push_back (pc (ParamIDs::xyMode, "XY Mode",
                     { "FILTER + REVERB", "FILTER + DELAY", "REVERB + DELAY", "SCREW + FILTER" }, 0));
    p.push_back (pb (ParamIDs::xyHold, "XY Hold", false));
    p.push_back (pb (ParamIDs::latchPads, "Latch Pads", false));

    auto deck = [&] (const char* pitch, const char* screw, const char* warmth,
                     const char* gain, const char* lo, const char* mid, const char* hi,
                     const char* filt, const char* vol, const char* play, const char* rev,
                     const char* stop, const char* start, const char* sync,
                     const char* host, const char* half, const char* file,
                     const char* tag)
    {
        p.push_back (pf (pitch, (juce::String (tag) + " Pitch").toRawUTF8(), -30.0f, 12.0f, 0.0f, 0.01f, "%"));
        p.push_back (pb (screw, (juce::String (tag) + " Screw").toRawUTF8(), false));
        p.push_back (pf (warmth, (juce::String (tag) + " Warmth").toRawUTF8(), 0.0f, 1.0f, 0.22f));
        p.push_back (pf (gain, (juce::String (tag) + " Gain").toRawUTF8(), -24.0f, 12.0f, 0.0f, 0.1f, "dB"));
        p.push_back (pf (lo, (juce::String (tag) + " EQ Low").toRawUTF8(), -24.0f, 6.0f, 0.0f, 0.1f, "dB"));
        p.push_back (pf (mid, (juce::String (tag) + " EQ Mid").toRawUTF8(), -24.0f, 6.0f, 0.0f, 0.1f, "dB"));
        p.push_back (pf (hi, (juce::String (tag) + " EQ High").toRawUTF8(), -24.0f, 6.0f, 0.0f, 0.1f, "dB"));
        p.push_back (pf (filt, (juce::String (tag) + " Filter").toRawUTF8(), -1.0f, 1.0f, 0.0f));
        p.push_back (pf (vol, (juce::String (tag) + " Volume").toRawUTF8(), 0.0f, 1.0f, 0.85f));
        p.push_back (pb (play, (juce::String (tag) + " Play").toRawUTF8(), true));
        p.push_back (pb (rev, (juce::String (tag) + " Reverse").toRawUTF8(), false));
        p.push_back (pb (stop, (juce::String (tag) + " Stop").toRawUTF8(), false));
        p.push_back (pb (start, (juce::String (tag) + " Start").toRawUTF8(), false));
        p.push_back (pb (sync, (juce::String (tag) + " Sync").toRawUTF8(), false));
        p.push_back (pb (host, (juce::String (tag) + " Host Sync").toRawUTF8(), false));
        p.push_back (pb (half, (juce::String (tag) + " Half/Screw").toRawUTF8(), false));
        p.push_back (pb (file, (juce::String (tag) + " File Mode").toRawUTF8(), false));
    };

    deck (ParamIDs::pitchA, ParamIDs::screwA, ParamIDs::warmthA, ParamIDs::gainA,
          ParamIDs::eqLowA, ParamIDs::eqMidA, ParamIDs::eqHighA, ParamIDs::filterA, ParamIDs::volumeA,
          ParamIDs::playA, ParamIDs::reverseA, ParamIDs::stopA, ParamIDs::startA, ParamIDs::syncA,
          ParamIDs::hostSyncA, ParamIDs::hostHalfA, ParamIDs::fileModeA, "A");
    deck (ParamIDs::pitchB, ParamIDs::screwB, ParamIDs::warmthB, ParamIDs::gainB,
          ParamIDs::eqLowB, ParamIDs::eqMidB, ParamIDs::eqHighB, ParamIDs::filterB, ParamIDs::volumeB,
          ParamIDs::playB, ParamIDs::reverseB, ParamIDs::stopB, ParamIDs::startB, ParamIDs::syncB,
          ParamIDs::hostSyncB, ParamIDs::hostHalfB, ParamIDs::fileModeB, "B");

    p.push_back (pf (ParamIDs::reverbMix, "Reverb Mix", 0.0f, 1.0f, 0.18f));
    p.push_back (pf (ParamIDs::reverbDecay, "Reverb Decay", 0.0f, 1.0f, 0.55f));
    p.push_back (pf (ParamIDs::reverbTone, "Reverb Tone", 0.0f, 1.0f, 0.45f));
    p.push_back (pb (ParamIDs::reverbOn, "Reverb On", true));
    p.push_back (pf (ParamIDs::delayMix, "Delay Mix", 0.0f, 1.0f, 0.0f));
    p.push_back (pf (ParamIDs::delayFeedback, "Delay Feedback", 0.0f, 0.95f, 0.35f));
    p.push_back (pf (ParamIDs::delayFilter, "Delay Filter", -1.0f, 1.0f, -0.15f));
    p.push_back (pc (ParamIDs::delayTime, "Delay Time", { "1/8", "1/8D", "1/4", "1/2" }, 2));
    p.push_back (pb (ParamIDs::delayOn, "Delay On", false));

    p.push_back (pb (ParamIDs::chop18, "Chop 1/8", false));
    p.push_back (pb (ParamIDs::chop14, "Chop 1/4", false));
    p.push_back (pb (ParamIDs::chop12, "Chop 1/2", false));
    p.push_back (pb (ParamIDs::chopBar, "Chop 1 Bar", false));

    return { p.begin(), p.end() };
}

const Preset* factoryPresets (int& count)
{
    static const Preset presets[] = {
        { "Init",              0.0f,  0.0f, false, false, 0.22f, 0.0f, 0, 0.18f, 0.55f, 0.00f, 0.35f, true,  false, 420.0f },
        { "June 27th Screw", -18.0f, -18.0f, true,  true,  0.55f, 0.0f, 0, 0.28f, 0.70f, 0.12f, 0.40f, true,  true,  900.0f },
        { "Double Cup Chop", -18.0f, -18.0f, true,  true,  0.40f, 0.0f, 0, 0.12f, 0.40f, 0.08f, 0.25f, true,  false, 180.0f },
        { "Slowed & Throwed",-22.0f, -22.0f, false, false, 0.62f, 0.0f, 1, 0.34f, 0.78f, 0.22f, 0.48f, true,  true,  1400.0f },
        { "Tape Brake Throw",-12.0f, -18.0f, false, true,  0.48f, 0.5f, 0, 0.16f, 0.50f, 0.30f, 0.55f, true,  true,  2500.0f },
        { "Houston Hall",    -18.0f, -18.0f, true,  true,  0.35f, 0.0f, 1, 0.46f, 0.88f, 0.10f, 0.30f, true,  false, 700.0f },
    };
    count = static_cast<int> (sizeof (presets) / sizeof (presets[0]));
    return presets;
}

void applyPreset (juce::AudioProcessorValueTreeState& apvts, int index)
{
    int count = 0;
    const auto* presets = factoryPresets (count);
    if (index < 0 || index >= count)
        return;

    const auto& pr = presets[index];
    auto set = [&] (const char* id, float v)
    {
        if (auto* p = apvts.getParameter (id))
            p->setValueNotifyingHost (p->convertTo0to1 (v));
    };
    auto setb = [&] (const char* id, bool v)
    {
        if (auto* p = apvts.getParameter (id))
            p->setValueNotifyingHost (v ? 1.0f : 0.0f);
    };

    set (ParamIDs::pitchA, pr.pitchA);
    set (ParamIDs::pitchB, pr.pitchB);
    setb (ParamIDs::screwA, pr.screwA);
    setb (ParamIDs::screwB, pr.screwB);
    set (ParamIDs::warmthA, pr.warmth);
    set (ParamIDs::warmthB, pr.warmth);
    set (ParamIDs::crossfader, pr.crossfader);
    if (auto* c = apvts.getParameter (ParamIDs::xfCurve))
        c->setValueNotifyingHost (pr.xfCurve == 0 ? 0.0f : 1.0f);
    set (ParamIDs::reverbMix, pr.reverbMix);
    set (ParamIDs::reverbDecay, pr.reverbDecay);
    set (ParamIDs::delayMix, pr.delayMix);
    set (ParamIDs::delayFeedback, pr.delayFeedback);
    setb (ParamIDs::reverbOn, pr.reverbOn);
    setb (ParamIDs::delayOn, pr.delayOn);
    set (ParamIDs::brakeTime, pr.brakeTime);
}

} // namespace slab
