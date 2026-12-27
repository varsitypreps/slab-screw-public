#pragma once

#include "Biquad.h"
#include "DspMath.h"
#include <juce_audio_basics/juce_audio_basics.h>

namespace slab
{

struct ChannelStripParams
{
    float gainDb = 0.0f;
    float eqLowDb = 0.0f;
    float eqMidDb = 0.0f;
    float eqHighDb = 0.0f;
    float filter = 0.0f;   // -1 LPF ... +1 HPF
    float volume = 0.8f;   // 0..1
};

class ChannelStrip
{
public:
    void prepare (double sampleRate) noexcept;
    void reset() noexcept;
    void setParams (const ChannelStripParams& p) noexcept;
    void process (juce::AudioBuffer<float>& buffer) noexcept;
    float peakL() const noexcept { return peakL_; }
    float peakR() const noexcept { return peakR_; }

private:
    double sampleRate_ = 44100.0;
    ChannelStripParams params_;
    Biquad lowL_, lowR_, midL_, midR_, highL_, highR_, filtL_, filtR_;
    float peakL_ = 0.0f, peakR_ = 0.0f;
    bool filterActive_ = false;
};

class DjMixer
{
public:
    void prepare (double sampleRate) noexcept;
    void reset() noexcept;
    void setChannel (int deck, const ChannelStripParams& p) noexcept;
    void setCrossfader (float position, CrossfadeCurve curve) noexcept;
    void setChop (bool chopA, bool chopB) noexcept;
    void setMaster (float masterGain, float dryWet) noexcept;
    void process (juce::AudioBuffer<float>& deckA,
                  juce::AudioBuffer<float>& deckB,
                  const juce::AudioBuffer<float>& dryInput,
                  juce::AudioBuffer<float>& output) noexcept;

    float peakA_L() const noexcept { return stripA_.peakL(); }
    float peakA_R() const noexcept { return stripA_.peakR(); }
    float peakB_L() const noexcept { return stripB_.peakL(); }
    float peakB_R() const noexcept { return stripB_.peakR(); }
    float masterPeakL() const noexcept { return masterPeakL_; }
    float masterPeakR() const noexcept { return masterPeakR_; }

private:
    ChannelStrip stripA_, stripB_;
    float xf_ = 0.0f;
    CrossfadeCurve curve_ = CrossfadeCurve::Sharp;
    bool chopA_ = false, chopB_ = false;
    float masterGain_ = 1.0f;
    float dryWet_ = 1.0f;
    float masterPeakL_ = 0.0f, masterPeakR_ = 0.0f;
};

} // namespace slab
