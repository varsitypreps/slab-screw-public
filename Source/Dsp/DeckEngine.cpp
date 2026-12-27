#include "DeckEngine.h"
#include <cmath>

namespace slab
{

void DeckEngine::prepare (double sampleRate, int maxBlock)
{
    sampleRate_ = sampleRate;
    liveSize_ = std::max (static_cast<int> (sampleRate * kLiveSeconds), maxBlock * 8);
    live_.setSize (2, liveSize_);
    scratch_.setSize (2, std::max (maxBlock, 32));
    warmth_.prepare (sampleRate);
    reset();
}

void DeckEngine::reset()
{
    live_.clear();
    liveWrite_ = 0;
    liveFilled_ = 0;
    liveRead_ = 0.0;
    lastLiveDelay_ = -1;
    liveReadPrimed_ = false;
    filePos_ = 0.0;
    cuePos_ = 0.0;
    brakeEnv_ = 1.0f;
    currentSpeed_ = 1.0f;
    playheadNorm_.store (0.0f);
    cueNorm_.store (0.0f);
    currentSpeedAtom_.store (1.0f);
    brakeEnvAtom_.store (1.0f);
    playing_.store (true);
    reversing_.store (false);
    braking_.store (false);
    spinning_.store (false);
    warmth_.reset();
}

void DeckEngine::loadFileBuffer (juce::AudioBuffer<float>&& buffer, double fileSampleRate)
{
    file_ = std::move (buffer);
    if (file_.getNumChannels() == 1)
    {
        juce::AudioBuffer<float> stereo (2, file_.getNumSamples());
        stereo.copyFrom (0, 0, file_, 0, 0, file_.getNumSamples());
        stereo.copyFrom (1, 0, file_, 0, 0, file_.getNumSamples());
        file_ = std::move (stereo);
    }
    fileLength_ = file_.getNumSamples();
    fileSampleRate_ = fileSampleRate > 1.0 ? fileSampleRate : sampleRate_;
    filePos_ = 0.0;
    cuePos_ = 0.0;
    playheadNorm_.store (0.0f);
    cueNorm_.store (0.0f);
}

void DeckEngine::play() noexcept
{
    playing_.store (true);
    braking_.store (false);
    spinning_.store (false);
}

void DeckEngine::pause() noexcept
{
    playing_.store (false);
}

void DeckEngine::cue() noexcept
{
    filePos_ = cuePos_;
    playing_.store (false);
    braking_.store (false);
    spinning_.store (false);
    brakeEnv_ = 1.0f;
    if (fileLength_ > 0)
        playheadNorm_.store (static_cast<float> (filePos_ / static_cast<double> (fileLength_)));
}

void DeckEngine::stopBrake() noexcept
{
    braking_.store (true);
    spinning_.store (false);
}

void DeckEngine::startSpin() noexcept
{
    spinning_.store (true);
    braking_.store (false);
    playing_.store (true);
}

void DeckEngine::setReverse (bool reverse) noexcept
{
    reversing_.store (reverse);
}

void DeckEngine::toggleReverse() noexcept
{
    reversing_.store (! reversing_.load());
}

void DeckEngine::seekNormalized (float pos01) noexcept
{
    const float p = clamp (pos01, 0.0f, 1.0f);
    if (fileLength_ > 0)
        filePos_ = static_cast<double> (p) * static_cast<double> (fileLength_ - 1);
    playheadNorm_.store (p);
}

void DeckEngine::setCueNormalized (float pos01) noexcept
{
    const float p = clamp (pos01, 0.0f, 1.0f);
    cueNorm_.store (p);
    if (fileLength_ > 0)
        cuePos_ = static_cast<double> (p) * static_cast<double> (fileLength_ - 1);
}

void DeckEngine::applyScratch (float deltaNormalized) noexcept
{
    if (mode_ == DeckMode::File && fileLength_ > 0)
    {
        filePos_ += static_cast<double> (deltaNormalized) * static_cast<double> (fileLength_);
        filePos_ = clampd (filePos_, 0.0, static_cast<double> (fileLength_ - 1));
        playheadNorm_.store (static_cast<float> (filePos_ / static_cast<double> (fileLength_)));
    }
    else if (liveSize_ > 0)
    {
        liveRead_ += static_cast<double> (deltaNormalized) * static_cast<double> (liveSize_);
        while (liveRead_ < 0.0)
            liveRead_ += liveSize_;
        while (liveRead_ >= liveSize_)
            liveRead_ -= liveSize_;
    }
}

void DeckEngine::writeLive (const juce::AudioBuffer<float>& input) noexcept
{
    const int n = input.getNumSamples();
    if (liveSize_ <= 0)
        return;

    for (int i = 0; i < n; ++i)
    {
        const float l = input.getNumChannels() > 0 ? input.getSample (0, i) : 0.0f;
        const float r = input.getNumChannels() > 1 ? input.getSample (1, i) : l;
        live_.setSample (0, liveWrite_, sanitize (l));
        live_.setSample (1, liveWrite_, sanitize (r));
        if (++liveWrite_ >= liveSize_)
            liveWrite_ = 0;
        if (liveFilled_ < liveSize_)
            ++liveFilled_;
    }
}

float DeckEngine::readHermite (const juce::AudioBuffer<float>& buf, int channel, double pos, int length, bool wrap) const noexcept
{
    if (length <= 3)
        return 0.0f;

    const int i1 = static_cast<int> (std::floor (pos));
    const float t = static_cast<float> (pos - std::floor (pos));
    auto at = [&] (int i) -> float
    {
        if (wrap)
            i = wrapIndex (i, length);
        else
            i = std::max (0, std::min (length - 1, i));
        return buf.getSample (channel, i);
    };
    return hermite (at (i1 - 1), at (i1), at (i1 + 1), at (i1 + 2), t);
}

float DeckEngine::readLive (int channel, double pos) const noexcept
{
    if (liveSize_ <= 3)
        return 0.0f;
    while (pos < 0.0)
        pos += liveSize_;
    while (pos >= liveSize_)
        pos -= liveSize_;
    return readHermite (live_, channel, pos, liveSize_, true);
}

float DeckEngine::targetSpeed (const DeckTransport& transport) const noexcept
{
    float pitch = transport.screw ? screwPitchPercent() : transport.pitchPercent;
    pitch = clamp (pitch, -30.0f, 12.0f);
    float speed = pitchPercentToRatio (pitch);
    speed += transport.scratchNudge;
    if (transport.reversing || reversing_.load())
        speed = -std::fabs (speed);
    return speed;
}

void DeckEngine::updateBrake (const DeckTransport& transport, int numSamples) noexcept
{
    const bool braking = transport.braking || braking_.load();
    const bool spinning = transport.spinningUp || spinning_.load();
    const float tau = std::max (0.02f, transport.brakeTimeMs * 0.001f);
    const float dt = static_cast<float> (numSamples) / static_cast<float> (sampleRate_);
    const float coeff = 1.0f - std::exp (-dt / (tau * 0.35f));

    if (braking)
        brakeEnv_ += (0.0f - brakeEnv_) * coeff;
    else if (spinning)
        brakeEnv_ += (1.0f - brakeEnv_) * coeff;
    else if (brakeEnv_ < 0.999f && playing_.load())
        brakeEnv_ += (1.0f - brakeEnv_) * coeff;

    if (brakeEnv_ < 0.0008f && braking)
    {
        brakeEnv_ = 0.0f;
        playing_.store (false);
        braking_.store (false);
    }
    if (brakeEnv_ > 0.999f && spinning)
    {
        brakeEnv_ = 1.0f;
        spinning_.store (false);
    }

    brakeEnvAtom_.store (brakeEnv_);
}

void DeckEngine::processLive (juce::AudioBuffer<float>& output, int numSamples,
                              const DeckTransport& transport, int extraDelaySamples) noexcept
{
    updateBrake (transport, numSamples);
    output.setSize (2, numSamples, false, false, true);
    output.clear();

    if (liveSize_ <= 0 || liveFilled_ < 8)
        return;

    const float speed = targetSpeed (transport) * brakeEnv_ * (transport.playing || playing_.load() || brakeEnv_ > 0.0f ? 1.0f : 0.0f);
    currentSpeed_ = speed;
    currentSpeedAtom_.store (speed);

    const int minLatency = 64;
    const int delay = std::max (minLatency, extraDelaySamples);

    // Keep the read head locked to write - delay when running at unity and not scratching.
    const bool unity = std::fabs (std::fabs (speed) - 1.0f) < 0.002f
                       && std::fabs (transport.scratchNudge) < 0.001f
                       && brakeEnv_ > 0.999f
                       && extraDelaySamples <= minLatency
                       && ! reversing_.load();

    if (! liveReadPrimed_ || delay != lastLiveDelay_ || unity)
    {
        // After writeLive(), liveWrite_ sits just past the newest sample.
        // Start reading the block that was just written, delayed by `delay`.
        liveRead_ = static_cast<double> (wrapIndex (liveWrite_ - delay - numSamples, liveSize_));
        liveReadPrimed_ = true;
        lastLiveDelay_ = delay;
    }

    for (int i = 0; i < numSamples; ++i)
    {
        output.setSample (0, i, readLive (0, liveRead_) * brakeEnv_);
        output.setSample (1, i, readLive (1, liveRead_) * brakeEnv_);
        liveRead_ += static_cast<double> (speed);
        while (liveRead_ < 0.0)
            liveRead_ += liveSize_;
        while (liveRead_ >= liveSize_)
            liveRead_ -= liveSize_;
    }

    warmth_.setAmount (transport.warmth);
    warmth_.process (output);

    const float lag = static_cast<float> (wrapIndex (liveWrite_ - static_cast<int> (liveRead_), liveSize_))
                      / static_cast<float> (liveSize_);
    playheadNorm_.store (lag);
}

void DeckEngine::processFile (juce::AudioBuffer<float>& output, int numSamples,
                              const DeckTransport& transport) noexcept
{
    updateBrake (transport, numSamples);
    output.setSize (2, numSamples, false, false, true);
    output.clear();

    if (fileLength_ <= 3)
        return;

    const bool playing = (transport.playing || playing_.load()) && brakeEnv_ > 0.0f;
    const float speed = playing ? targetSpeed (transport) * brakeEnv_ : 0.0f;
    currentSpeed_ = speed;
    currentSpeedAtom_.store (speed);

    const double step = static_cast<double> (speed) * (fileSampleRate_ / sampleRate_);

    for (int i = 0; i < numSamples; ++i)
    {
        output.setSample (0, i, readHermite (file_, 0, filePos_, fileLength_, false) * brakeEnv_);
        output.setSample (1, i, readHermite (file_, 1, filePos_, fileLength_, false) * brakeEnv_);
        filePos_ += step;
        if (filePos_ >= fileLength_ - 1)
        {
            filePos_ = static_cast<double> (fileLength_ - 1);
            playing_.store (false);
        }
        else if (filePos_ < 0.0)
        {
            filePos_ = 0.0;
            playing_.store (false);
        }
    }

    warmth_.setAmount (transport.warmth);
    warmth_.process (output);
    playheadNorm_.store (static_cast<float> (filePos_ / static_cast<double> (std::max (1, fileLength_ - 1))));
}

float DeckEngine::playheadNormalized() const noexcept
{
    return playheadNorm_.load();
}

void DeckEngine::copyLiveWaveform (float* dest, int numPoints) const noexcept
{
    if (dest == nullptr || numPoints <= 0 || liveSize_ <= 0)
        return;

    const int window = std::min (liveFilled_, static_cast<int> (sampleRate_ * 4.0));
    for (int i = 0; i < numPoints; ++i)
    {
        const int offset = window - 1 - (i * window) / std::max (1, numPoints);
        const int idx = wrapIndex (liveWrite_ - 1 - offset, liveSize_);
        const float s = 0.5f * (live_.getSample (0, idx) + live_.getSample (1, idx));
        dest[i] = s;
    }
}

void DeckEngine::copyFileWaveform (float* dest, int numPoints) const noexcept
{
    if (dest == nullptr || numPoints <= 0)
        return;

    if (fileLength_ <= 0)
    {
        std::fill (dest, dest + numPoints, 0.0f);
        return;
    }

    for (int i = 0; i < numPoints; ++i)
    {
        const int start = (i * fileLength_) / numPoints;
        const int end = std::max (start + 1, ((i + 1) * fileLength_) / numPoints);
        float peak = 0.0f;
        for (int s = start; s < end && s < fileLength_; ++s)
        {
            const float v = 0.5f * (file_.getSample (0, s) + std::fabs (file_.getSample (1, s)));
            peak = std::max (peak, std::fabs (file_.getSample (0, s)));
            juce::ignoreUnused (v);
        }
        dest[i] = peak;
    }
}

void DeckEngine::copyRecentMono (float* dest, int numSamples) const noexcept
{
    if (dest == nullptr || numSamples <= 0)
        return;

    if (mode_ == DeckMode::File && fileLength_ > 0)
    {
        const int start = std::max (0, static_cast<int> (filePos_) - numSamples);
        for (int i = 0; i < numSamples; ++i)
        {
            const int idx = std::min (fileLength_ - 1, start + i);
            dest[i] = 0.5f * (file_.getSample (0, idx) + file_.getSample (1, idx));
        }
        return;
    }

    for (int i = 0; i < numSamples; ++i)
    {
        const int idx = wrapIndex (liveWrite_ - numSamples + i, liveSize_);
        dest[i] = 0.5f * (live_.getSample (0, idx) + live_.getSample (1, idx));
    }
}

} // namespace slab
