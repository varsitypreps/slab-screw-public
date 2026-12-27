#pragma once

#include <algorithm>
#include <cmath>
#include <cstdint>

namespace slab
{

inline constexpr float kPi = 3.14159265358979323846f;
inline constexpr float kTwoPi = 6.28318530717958647692f;

inline float clamp (float v, float lo, float hi) noexcept
{
    return v < lo ? lo : (v > hi ? hi : v);
}

inline double clampd (double v, double lo, double hi) noexcept
{
    return v < lo ? lo : (v > hi ? hi : v);
}

inline float flushDenormal (float x) noexcept
{
    return std::fabs (x) < 1.0e-20f ? 0.0f : x;
}

inline bool isFiniteSample (float x) noexcept
{
    return std::isfinite (x);
}

inline float sanitize (float x) noexcept
{
    if (! std::isfinite (x))
        return 0.0f;
    return flushDenormal (x);
}

inline float dbToGain (float db) noexcept
{
    return std::pow (10.0f, db * 0.05f);
}

inline float gainToDb (float g) noexcept
{
    return 20.0f * std::log10 (std::max (g, 1.0e-8f));
}

inline float pitchPercentToRatio (float percent) noexcept
{
    return 1.0f + percent * 0.01f;
}

inline float ratioToPitchPercent (float ratio) noexcept
{
    return (ratio - 1.0f) * 100.0f;
}

inline float screwRatio() noexcept
{
    return 0.82f; // classic Houston -18%
}

inline float screwPitchPercent() noexcept
{
    return -18.0f;
}

/** Cubic Hermite interpolation for varispeed reads. */
inline float hermite (float y0, float y1, float y2, float y3, float t) noexcept
{
    const float c0 = y1;
    const float c1 = 0.5f * (y2 - y0);
    const float c2 = y0 - 2.5f * y1 + 2.0f * y2 - 0.5f * y3;
    const float c3 = 0.5f * (y3 - y0) + 1.5f * (y1 - y2);
    return ((c3 * t + c2) * t + c1) * t + c0;
}

inline float lerp (float a, float b, float t) noexcept
{
    return a + (b - a) * t;
}

inline float onePoleCoeff (float cutoffHz, float sampleRate) noexcept
{
    const float x = std::exp (-kTwoPi * std::max (cutoffHz, 1.0f) / std::max (sampleRate, 1.0f));
    return clamp (x, 0.0f, 0.9999f);
}

enum class CrossfadeCurve
{
    Sharp = 0,
    Smooth = 1
};

/** Crossfader position 0 = full A, 1 = full B. */
inline void crossfadeGains (float position, CrossfadeCurve curve, float& gainA, float& gainB) noexcept
{
    const float x = clamp (position, 0.0f, 1.0f);

    if (curve == CrossfadeCurve::Smooth)
    {
        const float a = std::cos (x * kPi * 0.5f);
        const float b = std::sin (x * kPi * 0.5f);
        gainA = a;
        gainB = b;
        return;
    }

    // SHARP: hold full level until the last 8% of travel, then slam.
    constexpr float edge = 0.08f;
    if (x <= edge)
    {
        gainA = 1.0f;
        gainB = 0.0f;
    }
    else if (x >= 1.0f - edge)
    {
        gainA = 0.0f;
        gainB = 1.0f;
    }
    else
    {
        const float t = (x - edge) / (1.0f - 2.0f * edge);
        gainA = 1.0f - t;
        gainB = t;
    }
}

inline float bpmMatchPitchPercent (float sourceBpm, float targetBpm) noexcept
{
    if (sourceBpm <= 1.0f || targetBpm <= 1.0f)
        return 0.0f;

    const float ratio = targetBpm / sourceBpm;
    return clamp (ratioToPitchPercent (ratio), -30.0f, 12.0f);
}

inline float effectiveBpm (float detectedBpm, float pitchPercent) noexcept
{
    return detectedBpm * pitchPercentToRatio (pitchPercent);
}

inline int staggerSamples (float beats, float bpm, double sampleRate) noexcept
{
    const float safeBpm = bpm > 1.0f ? bpm : 90.0f;
    const double seconds = (60.0 / static_cast<double> (safeBpm)) * static_cast<double> (beats);
    return std::max (1, static_cast<int> (std::llround (seconds * sampleRate)));
}

inline float midiToHz (float midi) noexcept
{
    return 440.0f * std::pow (2.0f, (midi - 69.0f) / 12.0f);
}

inline int wrapIndex (int i, int n) noexcept
{
    if (n <= 0)
        return 0;
    i %= n;
    return i < 0 ? i + n : i;
}

} // namespace slab
