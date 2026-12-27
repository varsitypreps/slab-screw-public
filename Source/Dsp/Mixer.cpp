#include "Mixer.h"
#include <cmath>

namespace slab
{

void ChannelStrip::prepare (double sampleRate) noexcept
{
    sampleRate_ = sampleRate;
    reset();
}

void ChannelStrip::reset() noexcept
{
    lowL_.reset(); lowR_.reset();
    midL_.reset(); midR_.reset();
    highL_.reset(); highR_.reset();
    filtL_.reset(); filtR_.reset();
    peakL_ = peakR_ = 0.0f;
}

void ChannelStrip::setParams (const ChannelStripParams& p) noexcept
{
    params_ = p;
    const float sr = static_cast<float> (sampleRate_);
    lowL_.setLowShelf (180.0f, p.eqLowDb, sr, 0.7f);
    lowR_.setLowShelf (180.0f, p.eqLowDb, sr, 0.7f);
    midL_.setPeak (1000.0f, p.eqMidDb, 0.8f, sr);
    midR_.setPeak (1000.0f, p.eqMidDb, 0.8f, sr);
    highL_.setHighShelf (4500.0f, p.eqHighDb, sr, 0.7f);
    highR_.setHighShelf (4500.0f, p.eqHighDb, sr, 0.7f);

    filterActive_ = std::fabs (p.filter) > 0.02f;
    if (p.filter < -0.02f)
    {
        const float cutoff = lerp (18000.0f, 180.0f, -p.filter);
        filtL_.setLowPass (cutoff, 0.85f, sr);
        filtR_.setLowPass (cutoff, 0.85f, sr);
    }
    else if (p.filter > 0.02f)
    {
        const float cutoff = lerp (40.0f, 8000.0f, p.filter);
        filtL_.setHighPass (cutoff, 0.85f, sr);
        filtR_.setHighPass (cutoff, 0.85f, sr);
    }
}

void ChannelStrip::process (juce::AudioBuffer<float>& buffer) noexcept
{
    const int n = buffer.getNumSamples();
    auto* l = buffer.getWritePointer (0);
    auto* r = buffer.getNumChannels() > 1 ? buffer.getWritePointer (1) : l;
    const float gain = dbToGain (params_.gainDb) * params_.volume;
    float pkL = 0.0f, pkR = 0.0f;

    for (int i = 0; i < n; ++i)
    {
        float sl = lowL_.process (l[i]);
        sl = midL_.process (sl);
        sl = highL_.process (sl);
        if (filterActive_)
            sl = filtL_.process (sl);
        sl = sanitize (sl * gain);
        l[i] = sl;
        pkL = std::max (pkL, std::fabs (sl));

        if (r != l)
        {
            float sr = lowR_.process (r[i]);
            sr = midR_.process (sr);
            sr = highR_.process (sr);
            if (filterActive_)
                sr = filtR_.process (sr);
            sr = sanitize (sr * gain);
            r[i] = sr;
            pkR = std::max (pkR, std::fabs (sr));
        }
        else
        {
            pkR = pkL;
        }
    }

    peakL_ = peakL_ * 0.85f + pkL * 0.15f;
    peakR_ = peakR_ * 0.85f + pkR * 0.15f;
}

void DjMixer::prepare (double sampleRate) noexcept
{
    stripA_.prepare (sampleRate);
    stripB_.prepare (sampleRate);
}

void DjMixer::reset() noexcept
{
    stripA_.reset();
    stripB_.reset();
    masterPeakL_ = masterPeakR_ = 0.0f;
}

void DjMixer::setChannel (int deck, const ChannelStripParams& p) noexcept
{
    if (deck == 0)
        stripA_.setParams (p);
    else
        stripB_.setParams (p);
}

void DjMixer::setCrossfader (float position, CrossfadeCurve curve) noexcept
{
    xf_ = clamp (position, 0.0f, 1.0f);
    curve_ = curve;
}

void DjMixer::setChop (bool chopA, bool chopB) noexcept
{
    chopA_ = chopA;
    chopB_ = chopB;
}

void DjMixer::setMaster (float masterGain, float dryWet) noexcept
{
    masterGain_ = masterGain;
    dryWet_ = clamp (dryWet, 0.0f, 1.0f);
}

void DjMixer::process (juce::AudioBuffer<float>& deckA,
                       juce::AudioBuffer<float>& deckB,
                       const juce::AudioBuffer<float>& dryInput,
                       juce::AudioBuffer<float>& output) noexcept
{
    stripA_.process (deckA);
    stripB_.process (deckB);

    float gA = 1.0f, gB = 0.0f;
    if (chopA_ && ! chopB_)
    {
        gA = 1.0f;
        gB = 0.0f;
    }
    else if (chopB_ && ! chopA_)
    {
        gA = 0.0f;
        gB = 1.0f;
    }
    else
    {
        crossfadeGains (xf_, curve_, gA, gB);
    }

    const int n = output.getNumSamples();
    const int chans = std::min (2, output.getNumChannels());
    float pkL = 0.0f, pkR = 0.0f;

    for (int ch = 0; ch < chans; ++ch)
    {
        auto* out = output.getWritePointer (ch);
        const auto* a = deckA.getReadPointer (std::min (ch, deckA.getNumChannels() - 1));
        const auto* b = deckB.getReadPointer (std::min (ch, deckB.getNumChannels() - 1));
        const auto* dry = dryInput.getNumChannels() > 0
                              ? dryInput.getReadPointer (std::min (ch, dryInput.getNumChannels() - 1))
                              : out;

        for (int i = 0; i < n; ++i)
        {
            const float wet = sanitize ((a[i] * gA + b[i] * gB) * masterGain_);
            const float mixed = sanitize (dry[i] * (1.0f - dryWet_) + wet * dryWet_);
            out[i] = mixed;
            if (ch == 0)
                pkL = std::max (pkL, std::fabs (mixed));
            else
                pkR = std::max (pkR, std::fabs (mixed));
        }
    }

    if (chans < 2)
        pkR = pkL;

    masterPeakL_ = masterPeakL_ * 0.85f + pkL * 0.15f;
    masterPeakR_ = masterPeakR_ * 0.85f + pkR * 0.15f;
}

} // namespace slab
