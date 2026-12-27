#pragma once

#include "DspMath.h"

namespace slab
{

struct Biquad
{
    float b0 = 1.0f, b1 = 0.0f, b2 = 0.0f, a1 = 0.0f, a2 = 0.0f;
    float z1 = 0.0f, z2 = 0.0f;

    void reset() noexcept { z1 = z2 = 0.0f; }

    float process (float x) noexcept
    {
        const float y = b0 * x + z1;
        z1 = b1 * x - a1 * y + z2;
        z2 = b2 * x - a2 * y;
        return sanitize (y);
    }

    void setLowShelf (float freq, float gainDb, float sampleRate, float slope = 0.7f) noexcept
    {
        setShelf (freq, gainDb, sampleRate, slope, true);
    }

    void setHighShelf (float freq, float gainDb, float sampleRate, float slope = 0.7f) noexcept
    {
        setShelf (freq, gainDb, sampleRate, slope, false);
    }

    void setPeak (float freq, float gainDb, float q, float sampleRate) noexcept
    {
        const float A = std::pow (10.0f, gainDb / 40.0f);
        const float w0 = kTwoPi * freq / sampleRate;
        const float cosw = std::cos (w0);
        const float sinw = std::sin (w0);
        const float alpha = sinw / (2.0f * std::max (q, 0.05f));

        const float nb0 = 1.0f + alpha * A;
        const float nb1 = -2.0f * cosw;
        const float nb2 = 1.0f - alpha * A;
        const float na0 = 1.0f + alpha / A;
        const float na1 = -2.0f * cosw;
        const float na2 = 1.0f - alpha / A;
        setNormalized (nb0, nb1, nb2, na0, na1, na2);
    }

    void setLowPass (float freq, float q, float sampleRate) noexcept
    {
        const float w0 = kTwoPi * clamp (freq, 20.0f, sampleRate * 0.45f) / sampleRate;
        const float cosw = std::cos (w0);
        const float sinw = std::sin (w0);
        const float alpha = sinw / (2.0f * std::max (q, 0.05f));
        const float nb0 = (1.0f - cosw) * 0.5f;
        const float nb1 = 1.0f - cosw;
        const float nb2 = (1.0f - cosw) * 0.5f;
        const float na0 = 1.0f + alpha;
        const float na1 = -2.0f * cosw;
        const float na2 = 1.0f - alpha;
        setNormalized (nb0, nb1, nb2, na0, na1, na2);
    }

    void setHighPass (float freq, float q, float sampleRate) noexcept
    {
        const float w0 = kTwoPi * clamp (freq, 20.0f, sampleRate * 0.45f) / sampleRate;
        const float cosw = std::cos (w0);
        const float sinw = std::sin (w0);
        const float alpha = sinw / (2.0f * std::max (q, 0.05f));
        const float nb0 = (1.0f + cosw) * 0.5f;
        const float nb1 = -(1.0f + cosw);
        const float nb2 = (1.0f + cosw) * 0.5f;
        const float na0 = 1.0f + alpha;
        const float na1 = -2.0f * cosw;
        const float na2 = 1.0f - alpha;
        setNormalized (nb0, nb1, nb2, na0, na1, na2);
    }

    void setBypass() noexcept
    {
        b0 = 1.0f;
        b1 = b2 = a1 = a2 = 0.0f;
    }

private:
    void setNormalized (float nb0, float nb1, float nb2, float na0, float na1, float na2) noexcept
    {
        const float inv = 1.0f / na0;
        b0 = nb0 * inv;
        b1 = nb1 * inv;
        b2 = nb2 * inv;
        a1 = na1 * inv;
        a2 = na2 * inv;
    }

    void setShelf (float freq, float gainDb, float sampleRate, float slope, bool low) noexcept
    {
        const float A = std::pow (10.0f, gainDb / 40.0f);
        const float w0 = kTwoPi * freq / sampleRate;
        const float cosw = std::cos (w0);
        const float sinw = std::sin (w0);
        const float alpha = sinw * 0.5f * std::sqrt ((A + 1.0f / A) * (1.0f / slope - 1.0f) + 2.0f);
        const float twoSqrtAAlpha = 2.0f * std::sqrt (A) * alpha;

        float nb0, nb1, nb2, na0, na1, na2;
        if (low)
        {
            nb0 = A * ((A + 1.0f) - (A - 1.0f) * cosw + twoSqrtAAlpha);
            nb1 = 2.0f * A * ((A - 1.0f) - (A + 1.0f) * cosw);
            nb2 = A * ((A + 1.0f) - (A - 1.0f) * cosw - twoSqrtAAlpha);
            na0 = (A + 1.0f) + (A - 1.0f) * cosw + twoSqrtAAlpha;
            na1 = -2.0f * ((A - 1.0f) + (A + 1.0f) * cosw);
            na2 = (A + 1.0f) + (A - 1.0f) * cosw - twoSqrtAAlpha;
        }
        else
        {
            nb0 = A * ((A + 1.0f) + (A - 1.0f) * cosw + twoSqrtAAlpha);
            nb1 = -2.0f * A * ((A - 1.0f) + (A + 1.0f) * cosw);
            nb2 = A * ((A + 1.0f) + (A - 1.0f) * cosw - twoSqrtAAlpha);
            na0 = (A + 1.0f) - (A - 1.0f) * cosw + twoSqrtAAlpha;
            na1 = 2.0f * ((A - 1.0f) - (A + 1.0f) * cosw);
            na2 = (A + 1.0f) - (A - 1.0f) * cosw - twoSqrtAAlpha;
        }
        setNormalized (nb0, nb1, nb2, na0, na1, na2);
    }
};

} // namespace slab
