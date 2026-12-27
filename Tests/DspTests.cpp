#include "Dsp/DeckEngine.h"
#include "Dsp/DspMath.h"
#include "Dsp/Effects.h"
#include "Dsp/Mixer.h"
#include "Dsp/TrackAnalyzer.h"
#include "Parameters.h"
#include "PluginProcessor.h"

#include <cmath>
#include <iostream>
#include <limits>
#include <string>
#include <vector>

namespace
{
int gFails = 0;
int gPasses = 0;

void expect (bool cond, const std::string& name)
{
    if (cond)
    {
        ++gPasses;
        std::cout << "  PASS  " << name << "\n";
    }
    else
    {
        ++gFails;
        std::cout << "  FAIL  " << name << "\n";
    }
}

void expectNear (float a, float b, float tol, const std::string& name)
{
    expect (std::fabs (a - b) <= tol, name + " (got " + std::to_string (a) + ", expected " + std::to_string (b) + ")");
}

bool bufferFinite (const juce::AudioBuffer<float>& b)
{
    for (int c = 0; c < b.getNumChannels(); ++c)
        for (int i = 0; i < b.getNumSamples(); ++i)
            if (! std::isfinite (b.getSample (c, i)))
                return false;
    return true;
}

float estimateFreq (const juce::AudioBuffer<float>& b, double sr)
{
    const int n = b.getNumSamples();
    int crossings = 0;
    const float* x = b.getReadPointer (0);
    for (int i = 1; i < n; ++i)
        if (x[i - 1] <= 0.0f && x[i] > 0.0f)
            ++crossings;
    const float seconds = static_cast<float> (n) / static_cast<float> (sr);
    return seconds > 0.0f ? static_cast<float> (crossings) / seconds : 0.0f;
}

juce::AudioBuffer<float> makeSine (double sr, float hz, float seconds, float amp = 0.5f)
{
    const int n = static_cast<int> (sr * seconds);
    juce::AudioBuffer<float> b (2, n);
    for (int i = 0; i < n; ++i)
    {
        const float s = amp * std::sin (slab::kTwoPi * hz * static_cast<float> (i) / static_cast<float> (sr));
        b.setSample (0, i, s);
        b.setSample (1, i, s);
    }
    return b;
}

juce::AudioBuffer<float> makeClickTrack (double sr, float bpm, float seconds)
{
    const int n = static_cast<int> (sr * seconds);
    juce::AudioBuffer<float> b (1, n);
    b.clear();
    const int period = std::max (1, static_cast<int> (std::lround (sr * 60.0 / bpm)));
    for (int beat = 0; beat * period < n; ++beat)
    {
        const int start = beat * period;
        for (int i = 0; i < 400 && start + i < n; ++i)
        {
            const float env = std::exp (-static_cast<float> (i) / 40.0f);
            const float s = env * std::sin (slab::kTwoPi * 80.0f * static_cast<float> (i) / static_cast<float> (sr));
            b.setSample (0, start + i, s);
        }
    }
    return b;
}

juce::AudioBuffer<float> makeChord (double sr, const std::vector<float>& freqs, float seconds)
{
    const int n = static_cast<int> (sr * seconds);
    juce::AudioBuffer<float> b (1, n);
    b.clear();
    for (int i = 0; i < n; ++i)
    {
        float s = 0.0f;
        for (float hz : freqs)
            s += std::sin (slab::kTwoPi * hz * static_cast<float> (i) / static_cast<float> (sr));
        b.setSample (0, i, 0.2f * s);
    }
    return b;
}

void testVarispeed()
{
    std::cout << "Varispeed / Screw\n";
    const double sr = 44100.0;
    slab::DeckEngine deck;
    deck.prepare (sr, 512);
    deck.setMode (slab::DeckMode::File);
    auto sine = makeSine (sr, 440.0f, 1.5f);
    deck.loadFileBuffer (std::move (sine), sr);
    deck.play();

    slab::DeckTransport t;
    t.playing = true;
    t.pitchPercent = 0.0f;
    t.warmth = 0.0f;
    juce::AudioBuffer<float> out (2, 512);
    juce::AudioBuffer<float> collected (1, static_cast<int> (sr));
    int written = 0;
    while (written + 512 <= collected.getNumSamples())
    {
        deck.processFile (out, 512, t);
        collected.copyFrom (0, written, out, 0, 0, 512);
        written += 512;
    }
    expect (bufferFinite (collected), "unity varispeed finite");
    expectNear (estimateFreq (collected, sr), 440.0f, 8.0f, "unity pitch ~440 Hz");

    deck.loadFileBuffer (makeSine (sr, 440.0f, 1.5f), sr);
    deck.play();
    t.screw = true;
    written = 0;
    collected.clear();
    while (written + 512 <= collected.getNumSamples())
    {
        deck.processFile (out, 512, t);
        collected.copyFrom (0, written, out, 0, 0, 512);
        written += 512;
    }
    expect (bufferFinite (collected), "screw varispeed finite");
    expectNear (estimateFreq (collected, sr), 440.0f * 0.82f, 10.0f, "screw pitch ~360.8 Hz");
    expectNear (slab::pitchPercentToRatio (-18.0f), 0.82f, 0.0001f, "screw ratio 0.82");
}

void testBrake()
{
    std::cout << "Stop / Start brake\n";
    const double sr = 44100.0;
    slab::DeckEngine deck;
    deck.prepare (sr, 512);
    deck.setMode (slab::DeckMode::File);
    deck.loadFileBuffer (makeSine (sr, 220.0f, 3.0f), sr);
    deck.play();

    slab::DeckTransport t;
    t.playing = true;
    t.warmth = 0.0f;
    t.brakeTimeMs = 120.0f;
    juce::AudioBuffer<float> out (2, 512);

    for (int i = 0; i < 8; ++i)
        deck.processFile (out, 512, t);

    deck.stopBrake();
    t.braking = true;
    float lastPeak = 1.0f;
    for (int i = 0; i < 40; ++i)
    {
        deck.processFile (out, 512, t);
        lastPeak = out.getMagnitude (0, 512);
    }
    expect (deck.brakeEnvelope() < 0.05f, "brake envelope reaches silence");
    expect (lastPeak < 0.05f, "braked output near silence");
    expect (bufferFinite (out), "brake output finite");

    deck.startSpin();
    t.braking = false;
    t.spinningUp = true;
    t.playing = true;
    for (int i = 0; i < 40; ++i)
        deck.processFile (out, 512, t);
    expect (deck.brakeEnvelope() > 0.9f, "spin-up envelope recovers");
    expect (out.getMagnitude (0, 512) > 0.1f, "spin-up restores audio");
}

void testLiveStaggerAndCrossfade()
{
    std::cout << "Live stagger + crossfader\n";
    float gA = 0, gB = 0;
    slab::crossfadeGains (0.0f, slab::CrossfadeCurve::Sharp, gA, gB);
    expectNear (gA, 1.0f, 0.001f, "sharp xf at 0 -> A");
    expectNear (gB, 0.0f, 0.001f, "sharp xf at 0 -> B silent");
    slab::crossfadeGains (1.0f, slab::CrossfadeCurve::Sharp, gA, gB);
    expectNear (gA, 0.0f, 0.001f, "sharp xf at 1 -> A silent");
    expectNear (gB, 1.0f, 0.001f, "sharp xf at 1 -> B");
    slab::crossfadeGains (0.5f, slab::CrossfadeCurve::Smooth, gA, gB);
    expectNear (gA, 0.7071f, 0.02f, "smooth xf centre A");
    expectNear (gB, 0.7071f, 0.02f, "smooth xf centre B");

    const double sr = 44100.0;
    slab::DeckEngine a, b;
    a.prepare (sr, 256);
    b.prepare (sr, 256);
    a.setMode (slab::DeckMode::Live);
    b.setMode (slab::DeckMode::Live);

    juce::AudioBuffer<float> in (2, 256);
    slab::DeckTransport t;
    t.warmth = 0.0f;
    t.playing = true;
    juce::AudioBuffer<float> outA (2, 256), outB (2, 256);

    // Prime buffers
    for (int blk = 0; blk < 40; ++blk)
    {
        for (int i = 0; i < 256; ++i)
        {
            const float s = (blk == 20 && i == 0) ? 1.0f : 0.0f;
            in.setSample (0, i, s);
            in.setSample (1, i, s);
        }
        a.writeLive (in);
        b.writeLive (in);
        a.processLive (outA, 256, t, 64);
        b.processLive (outB, 256, t, 2048);
    }
    expect (bufferFinite (outA) && bufferFinite (outB), "live decks finite");

    // Impulse response: Deck B delayed more than Deck A
    int peakA = -1, peakB = -1;
    float maxA = 0, maxB = 0;
    // Re-run a clean impulse capture
    a.reset();
    b.reset();
    a.prepare (sr, 256);
    b.prepare (sr, 256);
    std::vector<float> recA, recB;
    for (int blk = 0; blk < 30; ++blk)
    {
        in.clear();
        if (blk == 4)
        {
            in.setSample (0, 10, 1.0f);
            in.setSample (1, 10, 1.0f);
        }
        a.writeLive (in);
        b.writeLive (in);
        a.processLive (outA, 256, t, 64);
        b.processLive (outB, 256, t, 4096);
        for (int i = 0; i < 256; ++i)
        {
            recA.push_back (outA.getSample (0, i));
            recB.push_back (outB.getSample (0, i));
        }
    }
    for (int i = 0; i < static_cast<int> (recA.size()); ++i)
    {
        if (std::fabs (recA[static_cast<size_t> (i)]) > maxA) { maxA = std::fabs (recA[static_cast<size_t> (i)]); peakA = i; }
        if (std::fabs (recB[static_cast<size_t> (i)]) > maxB) { maxB = std::fabs (recB[static_cast<size_t> (i)]); peakB = i; }
    }
    expect (peakA >= 0 && peakB >= 0 && maxA > 0.05f && maxB > 0.05f, "stagger peaks found");
    expect (peakB > peakA + 1000, "deck B stagger behind deck A");
}

void testBpm()
{
    std::cout << "Auto BPM\n";
    const double sr = 44100.0;
    for (float bpm : { 80.0f, 90.0f, 120.0f })
    {
        auto click = makeClickTrack (sr, bpm, 8.0f);
        const float detected = slab::TrackAnalyzer::detectBpmFromMono (click.getReadPointer (0), click.getNumSamples(), sr);
        expectNear (detected, bpm, 3.0f, "BPM detect " + std::to_string (static_cast<int> (bpm)));
    }
}

void testKey()
{
    std::cout << "Auto Key\n";
    const double sr = 44100.0;
    int key = -1;
    bool minor = false;
    float conf = 0.0f;

    auto gmin = makeChord (sr, { 196.00f, 233.08f, 293.66f }, 2.0f); // G Bb D
    slab::TrackAnalyzer::detectKeyFromMono (gmin.getReadPointer (0), gmin.getNumSamples(), sr, key, minor, conf);
    expect (key == 7 && minor, "G minor detected (key=" + std::to_string (key) + " minor=" + std::to_string (minor) + ")");
    expect (slab::TrackAnalyzer::camelotFor (7, true) == "6A", "G minor Camelot 6A");

    auto cmaj = makeChord (sr, { 261.63f, 329.63f, 392.00f }, 2.0f); // C E G
    slab::TrackAnalyzer::detectKeyFromMono (cmaj.getReadPointer (0), cmaj.getNumSamples(), sr, key, minor, conf);
    expect (key == 0 && ! minor, "C major detected (key=" + std::to_string (key) + " minor=" + std::to_string (minor) + ")");
    expect (slab::TrackAnalyzer::camelotFor (0, false) == "8B", "C major Camelot 8B");

    auto amin = makeChord (sr, { 220.00f, 261.63f, 329.63f }, 2.0f); // A C E
    slab::TrackAnalyzer::detectKeyFromMono (amin.getReadPointer (0), amin.getNumSamples(), sr, key, minor, conf);
    expect (key == 9 && minor, "A minor detected (key=" + std::to_string (key) + " minor=" + std::to_string (minor) + ")");
    expect (slab::TrackAnalyzer::camelotFor (9, true) == "8A", "A minor Camelot 8A");
}

void testSyncMath()
{
    std::cout << "BPM Match / Sync\n";
    expectNear (slab::bpmMatchPitchPercent (100.0f, 82.0f), -18.0f, 0.01f, "100 -> 82 is -18%");
    expectNear (slab::bpmMatchPitchPercent (90.0f, 90.0f), 0.0f, 0.01f, "matched tempos 0%");
    expectNear (slab::effectiveBpm (100.0f, -18.0f), 82.0f, 0.01f, "effective screwed BPM");
    expect (slab::bpmMatchPitchPercent (80.0f, 120.0f) <= 12.0f, "sync pitch clamped to +12");
    expectNear (slab::staggerSamples (1.0f, 120.0f, 48000.0), 24000.0f, 1.0f, "1 beat at 120/48k");
}

void testFxAndSafety()
{
    std::cout << "FX, EQ, Beat Repeat, Bypass, NaN\n";
    const double sr = 44100.0;
    juce::AudioBuffer<float> buf (2, 2048);
    buf.clear();
    buf.setSample (0, 0, 1.0f);
    buf.setSample (1, 0, 1.0f);

    slab::SyrupReverb rev;
    rev.prepare (sr, 512);
    rev.setParams (0.6f, 0.7f, 0.5f, true);
    auto revBuf = buf;
    rev.process (revBuf);
    expect (bufferFinite (revBuf), "reverb finite");
    expect (revBuf.getMagnitude (0, 2048) > 0.0f, "reverb produces tail");

    slab::ThrowDelay del;
    del.prepare (sr, 512);
    const float ms = slab::ThrowDelay::divisionToMs (2, 120.0f); // 1/4 at 120 = 500ms
    expectNear (ms, 500.0f, 0.1f, "delay 1/4 at 120 BPM");
    del.setParams (1.0f, 0.0f, 0.0f, 10.0f, true); // 10 ms
    auto dBuf = buf;
    // process enough samples
    juce::AudioBuffer<float> longBuf (2, 2048);
    longBuf.clear();
    longBuf.setSample (0, 0, 1.0f);
    longBuf.setSample (1, 0, 1.0f);
    del.process (longBuf);
    expect (bufferFinite (longBuf), "delay finite");
    const int delaySamp = static_cast<int> (0.010 * sr);
    expect (std::fabs (longBuf.getSample (0, delaySamp)) > 0.2f, "delay tap appears");

    slab::ChannelStrip strip;
    strip.prepare (sr);
    slab::ChannelStripParams p;
    p.eqLowDb = 6.0f;
    p.volume = 1.0f;
    strip.setParams (p);
    auto low = makeSine (sr, 80.0f, 0.2f, 0.25f);
    const float before = low.getRMSLevel (0, 0, low.getNumSamples());
    strip.process (low);
    expect (low.getRMSLevel (0, 0, low.getNumSamples()) > before, "low EQ boost increases level");
    expect (bufferFinite (low), "EQ finite");

    p.eqLowDb = 0.0f;
    p.filter = -0.9f;
    strip.reset();
    strip.setParams (p);
    auto bright = makeSine (sr, 8000.0f, 0.2f, 0.4f);
    const float bBefore = bright.getRMSLevel (0, 0, bright.getNumSamples());
    strip.process (bright);
    expect (bright.getRMSLevel (0, 0, bright.getNumSamples()) < bBefore * 0.6f, "DJ LPF attenuates highs");

    slab::BeatRepeat br;
    br.prepare (sr, 512);
    br.setTempo (120.0f);
    juce::AudioBuffer<float> hist (2, 512);
    for (int blk = 0; blk < 20; ++blk)
    {
        for (int i = 0; i < 512; ++i)
        {
            hist.setSample (0, i, static_cast<float> (blk));
            hist.setSample (1, i, static_cast<float> (blk));
        }
        br.process (hist);
    }
    br.trigger (1, true); // 1/4
    hist.clear();
    br.process (hist);
    expect (bufferFinite (hist), "beat repeat finite");
    expect (br.isActive(), "beat repeat active");

    // Processor bypass identity + NaN safety
    SlabScrewProcessor proc;
    proc.prepareToPlay (sr, 256);
    if (auto* bp = proc.apvts.getParameter (slab::ParamIDs::bypass))
        bp->setValueNotifyingHost (1.0f);

    juce::AudioBuffer<float> io (2, 256);
    juce::MidiBuffer midi;
    for (int i = 0; i < 256; ++i)
    {
        const float s = 0.3f * std::sin (0.1f * static_cast<float> (i));
        io.setSample (0, i, s);
        io.setSample (1, i, s);
    }
    juce::AudioBuffer<float> dry;
    dry.makeCopyOf (io);
    proc.processBlock (io, midi);
    float maxDiff = 0.0f;
    for (int i = 0; i < 256; ++i)
        maxDiff = std::max (maxDiff, std::fabs (io.getSample (0, i) - dry.getSample (0, i)));
    expect (maxDiff < 1.0e-6f, "bypass identity");

    if (auto* bp = proc.apvts.getParameter (slab::ParamIDs::bypass))
        bp->setValueNotifyingHost (0.0f);
    io.setSample (0, 3, std::numeric_limits<float>::quiet_NaN());
    io.setSample (1, 7, std::numeric_limits<float>::infinity());
    proc.processBlock (io, midi);
    expect (bufferFinite (io), "processor sanitizes NaN/Inf");

    juce::AudioBuffer<float> zeros (2, 256);
    zeros.clear();
    for (int i = 0; i < 8; ++i)
        proc.processBlock (zeros, midi);
    expect (bufferFinite (zeros), "denormal / silence safe");
}
} // namespace

int main()
{
    juce::ScopedJuceInitialiser_GUI init;

    std::cout << "Slab Screw DSP tests\n";
    testVarispeed();
    testBrake();
    testLiveStaggerAndCrossfade();
    testBpm();
    testKey();
    testSyncMath();
    testFxAndSafety();

    std::cout << "\n" << gPasses << " passed, " << gFails << " failed\n";
    return gFails == 0 ? 0 : 1;
}
