#pragma once

#include "Biquad.h"
#include "DspMath.h"
#include <juce_audio_basics/juce_audio_basics.h>
#include <vector>

namespace slab
{

class SyrupReverb
{
public:
    void prepare (double sampleRate, int maxBlock);
    void reset();
    void setParams (float mix, float decay, float tone, bool enabled) noexcept;
    void process (juce::AudioBuffer<float>& buffer) noexcept;

private:
    struct Comb
    {
        std::vector<float> buf;
        int idx = 0;
        float filterStore = 0.0f;
        float process (float input, float feedback, float damp) noexcept;
        void reset();
    };

    struct Allpass
    {
        std::vector<float> buf;
        int idx = 0;
        float process (float input) noexcept;
        void reset();
    };

    double sampleRate_ = 44100.0;
    float mix_ = 0.0f;
    float feedback_ = 0.78f;
    float damp_ = 0.35f;
    bool enabled_ = false;
    Comb combsL_[8], combsR_[8];
    Allpass apL_[4], apR_[4];
};

class ThrowDelay
{
public:
    void prepare (double sampleRate, int maxBlock);
    void reset();
    void setParams (float mix, float feedback, float filter, float delayMs, bool enabled) noexcept;
    void process (juce::AudioBuffer<float>& buffer) noexcept;
    static float divisionToMs (int divisionIndex, float bpm) noexcept;

private:
    double sampleRate_ = 44100.0;
    float mix_ = 0.0f;
    float feedback_ = 0.35f;
    float filter_ = 0.0f;
    float delaySamples_ = 22050.0f;
    bool enabled_ = false;
    std::vector<float> bufL_, bufR_;
    int write_ = 0;
    Biquad toneL_, toneR_;
};

class BeatRepeat
{
public:
    void prepare (double sampleRate, int maxBlock);
    void reset();
    void setTempo (float bpm) noexcept { bpm_ = bpm > 1.0f ? bpm : 90.0f; }
    void trigger (int divisionIndex, bool latch) noexcept;
    void release (int divisionIndex) noexcept;
    void process (juce::AudioBuffer<float>& buffer) noexcept;
    bool isActive() const noexcept { return active_; }

private:
    double sampleRate_ = 44100.0;
    float bpm_ = 90.0f;
    std::vector<float> histL_, histR_;
    std::vector<float> loopL_, loopR_;
    int histWrite_ = 0;
    int histSize_ = 0;
    int loopLen_ = 0;
    int loopPos_ = 0;
    bool active_ = false;
    bool latched_ = false;
    int activeDiv_ = -1;
};

class WarmthProcessor
{
public:
    void prepare (double sampleRate) noexcept;
    void reset() noexcept;
    void setAmount (float warmth01) noexcept { amount_ = clamp (warmth01, 0.0f, 1.0f); }
    void process (juce::AudioBuffer<float>& buffer) noexcept;

private:
    float amount_ = 0.0f;
    Biquad lowL_, lowR_;
    float sampleRate_ = 44100.0f;
};

} // namespace slab
