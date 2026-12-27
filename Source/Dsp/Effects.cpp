#include "Effects.h"
#include <algorithm>
#include <cmath>

namespace slab
{

void SyrupReverb::Comb::reset()
{
    std::fill (buf.begin(), buf.end(), 0.0f);
    idx = 0;
    filterStore = 0.0f;
}

float SyrupReverb::Comb::process (float input, float feedback, float damp) noexcept
{
    if (buf.empty())
        return 0.0f;

    const float output = buf[static_cast<size_t> (idx)];
    filterStore = sanitize (output * (1.0f - damp) + filterStore * damp);
    buf[static_cast<size_t> (idx)] = sanitize (input + filterStore * feedback);
    if (++idx >= static_cast<int> (buf.size()))
        idx = 0;
    return output;
}

void SyrupReverb::Allpass::reset()
{
    std::fill (buf.begin(), buf.end(), 0.0f);
    idx = 0;
}

float SyrupReverb::Allpass::process (float input) noexcept
{
    if (buf.empty())
        return input;

    const float bufout = buf[static_cast<size_t> (idx)];
    const float output = -input + bufout;
    buf[static_cast<size_t> (idx)] = sanitize (input + bufout * 0.5f);
    if (++idx >= static_cast<int> (buf.size()))
        idx = 0;
    return output;
}

void SyrupReverb::prepare (double sampleRate, int)
{
    sampleRate_ = sampleRate;
    const float scale = static_cast<float> (sampleRate / 44100.0);
    const int combTuneL[8] = { 1116, 1188, 1277, 1356, 1422, 1491, 1557, 1617 };
    const int combTuneR[8] = { 1139, 1211, 1300, 1379, 1445, 1514, 1580, 1640 };
    const int apTuneL[4] = { 556, 441, 341, 225 };
    const int apTuneR[4] = { 579, 464, 364, 248 };

    for (int i = 0; i < 8; ++i)
    {
        combsL_[i].buf.assign (static_cast<size_t> (std::max (8, static_cast<int> (combTuneL[i] * scale))), 0.0f);
        combsR_[i].buf.assign (static_cast<size_t> (std::max (8, static_cast<int> (combTuneR[i] * scale))), 0.0f);
    }
    for (int i = 0; i < 4; ++i)
    {
        apL_[i].buf.assign (static_cast<size_t> (std::max (4, static_cast<int> (apTuneL[i] * scale))), 0.0f);
        apR_[i].buf.assign (static_cast<size_t> (std::max (4, static_cast<int> (apTuneR[i] * scale))), 0.0f);
    }
    reset();
}

void SyrupReverb::reset()
{
    for (auto& c : combsL_) c.reset();
    for (auto& c : combsR_) c.reset();
    for (auto& a : apL_) a.reset();
    for (auto& a : apR_) a.reset();
}

void SyrupReverb::setParams (float mix, float decay, float tone, bool enabled) noexcept
{
    mix_ = clamp (mix, 0.0f, 1.0f);
    feedback_ = clamp (0.55f + decay * 0.42f, 0.2f, 0.97f);
    damp_ = clamp (0.15f + (1.0f - tone) * 0.7f, 0.05f, 0.9f);
    enabled_ = enabled;
}

void SyrupReverb::process (juce::AudioBuffer<float>& buffer) noexcept
{
    if (! enabled_ || mix_ <= 0.0001f)
        return;

    const int n = buffer.getNumSamples();
    auto* l = buffer.getWritePointer (0);
    auto* r = buffer.getNumChannels() > 1 ? buffer.getWritePointer (1) : l;

    for (int i = 0; i < n; ++i)
    {
        const float inL = l[i];
        const float inR = r[i];
        const float input = (inL + inR) * 0.015f;

        float outL = 0.0f, outR = 0.0f;
        for (int c = 0; c < 8; ++c)
        {
            outL += combsL_[c].process (input, feedback_, damp_);
            outR += combsR_[c].process (input, feedback_, damp_);
        }
        for (int a = 0; a < 4; ++a)
        {
            outL = apL_[a].process (outL);
            outR = apR_[a].process (outR);
        }

        l[i] = sanitize (inL * (1.0f - mix_) + outL * mix_);
        if (r != l)
            r[i] = sanitize (inR * (1.0f - mix_) + outR * mix_);
    }
}

void ThrowDelay::prepare (double sampleRate, int)
{
    sampleRate_ = sampleRate;
    const int maxDelay = static_cast<int> (sampleRate * 4.0) + 8;
    bufL_.assign (static_cast<size_t> (maxDelay), 0.0f);
    bufR_.assign (static_cast<size_t> (maxDelay), 0.0f);
    toneL_.setLowPass (6000.0f, 0.7f, static_cast<float> (sampleRate));
    toneR_.setLowPass (6000.0f, 0.7f, static_cast<float> (sampleRate));
    reset();
}

void ThrowDelay::reset()
{
    std::fill (bufL_.begin(), bufL_.end(), 0.0f);
    std::fill (bufR_.begin(), bufR_.end(), 0.0f);
    write_ = 0;
    toneL_.reset();
    toneR_.reset();
}

void ThrowDelay::setParams (float mix, float feedback, float filter, float delayMs, bool enabled) noexcept
{
    mix_ = clamp (mix, 0.0f, 1.0f);
    feedback_ = clamp (feedback, 0.0f, 0.95f);
    filter_ = clamp (filter, -1.0f, 1.0f);
    delaySamples_ = clamp (delayMs * 0.001f * static_cast<float> (sampleRate_), 1.0f,
                           static_cast<float> (bufL_.size() > 4 ? bufL_.size() - 4 : 1));
    enabled_ = enabled;

    const float sr = static_cast<float> (sampleRate_);
    if (filter_ < -0.02f)
    {
        const float cutoff = lerp (800.0f, 12000.0f, 1.0f + filter_);
        toneL_.setLowPass (cutoff, 0.7f, sr);
        toneR_.setLowPass (cutoff, 0.7f, sr);
    }
    else if (filter_ > 0.02f)
    {
        const float cutoff = lerp (80.0f, 4000.0f, filter_);
        toneL_.setHighPass (cutoff, 0.7f, sr);
        toneR_.setHighPass (cutoff, 0.7f, sr);
    }
    else
    {
        toneL_.setBypass();
        toneR_.setBypass();
    }
}

float ThrowDelay::divisionToMs (int divisionIndex, float bpm) noexcept
{
    const float safeBpm = bpm > 1.0f ? bpm : 90.0f;
    const float beatMs = 60000.0f / safeBpm;
    switch (divisionIndex)
    {
        case 0: return beatMs * 0.5f;          // 1/8
        case 1: return beatMs * 0.75f;         // 1/8D
        case 2: return beatMs;                 // 1/4
        case 3: return beatMs * 2.0f;          // 1/2
        default: return beatMs;
    }
}

void ThrowDelay::process (juce::AudioBuffer<float>& buffer) noexcept
{
    if (! enabled_ || mix_ <= 0.0001f || bufL_.empty())
        return;

    const int n = buffer.getNumSamples();
    const int size = static_cast<int> (bufL_.size());
    auto* l = buffer.getWritePointer (0);
    auto* r = buffer.getNumChannels() > 1 ? buffer.getWritePointer (1) : l;

    for (int i = 0; i < n; ++i)
    {
        float readPos = static_cast<float> (write_) - delaySamples_;
        while (readPos < 0.0f)
            readPos += static_cast<float> (size);

        const int i0 = static_cast<int> (readPos) % size;
        const int i1 = (i0 + 1) % size;
        const float frac = readPos - std::floor (readPos);
        const float dL = lerp (bufL_[static_cast<size_t> (i0)], bufL_[static_cast<size_t> (i1)], frac);
        const float dR = lerp (bufR_[static_cast<size_t> (i0)], bufR_[static_cast<size_t> (i1)], frac);
        const float fL = toneL_.process (dL);
        const float fR = toneR_.process (dR);

        bufL_[static_cast<size_t> (write_)] = sanitize (l[i] + fL * feedback_);
        bufR_[static_cast<size_t> (write_)] = sanitize (r[i] + fR * feedback_);
        if (++write_ >= size)
            write_ = 0;

        l[i] = sanitize (l[i] * (1.0f - mix_) + fL * mix_);
        if (r != l)
            r[i] = sanitize (r[i] * (1.0f - mix_) + fR * mix_);
    }
}

void BeatRepeat::prepare (double sampleRate, int)
{
    sampleRate_ = sampleRate;
    histSize_ = static_cast<int> (sampleRate * 8.0);
    histL_.assign (static_cast<size_t> (histSize_), 0.0f);
    histR_.assign (static_cast<size_t> (histSize_), 0.0f);
    loopL_.assign (static_cast<size_t> (histSize_), 0.0f);
    loopR_.assign (static_cast<size_t> (histSize_), 0.0f);
    reset();
}

void BeatRepeat::reset()
{
    std::fill (histL_.begin(), histL_.end(), 0.0f);
    std::fill (histR_.begin(), histR_.end(), 0.0f);
    histWrite_ = 0;
    loopLen_ = 0;
    loopPos_ = 0;
    active_ = false;
    latched_ = false;
    activeDiv_ = -1;
}

void BeatRepeat::trigger (int divisionIndex, bool latch) noexcept
{
    if (histSize_ <= 0)
        return;

    const float beats = divisionIndex == 0 ? 0.5f
                      : divisionIndex == 1 ? 1.0f
                      : divisionIndex == 2 ? 2.0f
                                           : 4.0f;
    const int len = staggerSamples (beats, bpm_, sampleRate_);
    loopLen_ = std::min (len, histSize_ - 1);
    if (loopLen_ < 8)
        loopLen_ = 8;

    for (int i = 0; i < loopLen_; ++i)
    {
        const int idx = wrapIndex (histWrite_ - loopLen_ + i, histSize_);
        loopL_[static_cast<size_t> (i)] = histL_[static_cast<size_t> (idx)];
        loopR_[static_cast<size_t> (i)] = histR_[static_cast<size_t> (idx)];
    }

    loopPos_ = 0;
    active_ = true;
    latched_ = latch;
    activeDiv_ = divisionIndex;
}

void BeatRepeat::release (int divisionIndex) noexcept
{
    if (! latched_ && activeDiv_ == divisionIndex)
    {
        active_ = false;
        activeDiv_ = -1;
    }
}

void BeatRepeat::process (juce::AudioBuffer<float>& buffer) noexcept
{
    const int n = buffer.getNumSamples();
    auto* l = buffer.getWritePointer (0);
    auto* r = buffer.getNumChannels() > 1 ? buffer.getWritePointer (1) : l;

    for (int i = 0; i < n; ++i)
    {
        histL_[static_cast<size_t> (histWrite_)] = l[i];
        histR_[static_cast<size_t> (histWrite_)] = r[i];
        if (++histWrite_ >= histSize_)
            histWrite_ = 0;

        if (active_ && loopLen_ > 0)
        {
            l[i] = loopL_[static_cast<size_t> (loopPos_)];
            if (r != l)
                r[i] = loopR_[static_cast<size_t> (loopPos_)];
            if (++loopPos_ >= loopLen_)
                loopPos_ = 0;
        }
    }
}

void WarmthProcessor::prepare (double sampleRate) noexcept
{
    sampleRate_ = static_cast<float> (sampleRate);
    lowL_.setLowShelf (140.0f, 0.0f, sampleRate_, 0.7f);
    lowR_.setLowShelf (140.0f, 0.0f, sampleRate_, 0.7f);
}

void WarmthProcessor::reset() noexcept
{
    lowL_.reset();
    lowR_.reset();
}

void WarmthProcessor::process (juce::AudioBuffer<float>& buffer) noexcept
{
    if (amount_ <= 0.001f)
        return;

    const float shelfDb = amount_ * 3.5f;
    lowL_.setLowShelf (140.0f, shelfDb, sampleRate_, 0.7f);
    lowR_.setLowShelf (140.0f, shelfDb, sampleRate_, 0.7f);

    const int n = buffer.getNumSamples();
    auto* l = buffer.getWritePointer (0);
    auto* r = buffer.getNumChannels() > 1 ? buffer.getWritePointer (1) : l;
    const float drive = 1.0f + amount_ * 1.8f;
    const float makeup = 1.0f / std::tanh (drive);

    for (int i = 0; i < n; ++i)
    {
        float sl = lowL_.process (l[i]);
        sl = std::tanh (sl * drive) * makeup;
        l[i] = sanitize (lerp (l[i], sl, amount_));

        if (r != l)
        {
            float sr = lowR_.process (r[i]);
            sr = std::tanh (sr * drive) * makeup;
            r[i] = sanitize (lerp (r[i], sr, amount_));
        }
    }
}

} // namespace slab
