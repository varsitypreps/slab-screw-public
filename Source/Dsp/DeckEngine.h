#pragma once

#include "DspMath.h"
#include "Effects.h"
#include <juce_audio_basics/juce_audio_basics.h>
#include <atomic>
#include <vector>

namespace slab
{

enum class DeckMode
{
    Live = 0,
    File = 1
};

struct DeckTransport
{
    bool playing = true;
    bool reversing = false;
    bool braking = false;
    bool spinningUp = false;
    float pitchPercent = 0.0f;
    bool screw = false;
    float warmth = 0.25f;
    float brakeTimeMs = 420.0f;
    float scratchNudge = 0.0f; // extra speed from platter drag, -2..+2
};

class DeckEngine
{
public:
    void prepare (double sampleRate, int maxBlock);
    void reset();

    void setMode (DeckMode mode) noexcept { mode_ = mode; }
    DeckMode mode() const noexcept { return mode_; }

    void loadFileBuffer (juce::AudioBuffer<float>&& buffer, double fileSampleRate);
    bool hasFile() const noexcept { return fileLength_ > 0; }
    int fileLength() const noexcept { return fileLength_; }
    double fileSampleRate() const noexcept { return fileSampleRate_; }

    void play() noexcept;
    void pause() noexcept;
    void cue() noexcept;
    void stopBrake() noexcept;
    void startSpin() noexcept;
    void setReverse (bool reverse) noexcept;
    void toggleReverse() noexcept;
    void seekNormalized (float pos01) noexcept;
    void setCueNormalized (float pos01) noexcept;

    /** Live input is written every block. Deck B can read a staggered tap. */
    void writeLive (const juce::AudioBuffer<float>& input) noexcept;
    void processLive (juce::AudioBuffer<float>& output, int numSamples,
                      const DeckTransport& transport, int extraDelaySamples) noexcept;
    void processFile (juce::AudioBuffer<float>& output, int numSamples,
                      const DeckTransport& transport) noexcept;

    void applyScratch (float deltaNormalized) noexcept;

    float playheadNormalized() const noexcept;
    float cueNormalized() const noexcept { return cueNorm_.load(); }
    float currentSpeed() const noexcept { return currentSpeedAtom_.load(); }
    float brakeEnvelope() const noexcept { return brakeEnvAtom_.load(); }
    bool isPlaying() const noexcept { return playing_.load(); }
    bool isReversing() const noexcept { return reversing_.load(); }

    void copyLiveWaveform (float* dest, int numPoints) const noexcept;
    void copyFileWaveform (float* dest, int numPoints) const noexcept;
    void copyRecentMono (float* dest, int numSamples) const noexcept;

    const juce::AudioBuffer<float>& fileBuffer() const noexcept { return file_; }

private:
    float readHermite (const juce::AudioBuffer<float>& buf, int channel, double pos, int length, bool wrap) const noexcept;
    float readLive (int channel, double pos) const noexcept;
    void updateBrake (const DeckTransport& transport, int numSamples) noexcept;
    float targetSpeed (const DeckTransport& transport) const noexcept;

    double sampleRate_ = 44100.0;
    DeckMode mode_ = DeckMode::Live;

    juce::AudioBuffer<float> file_;
    double fileSampleRate_ = 44100.0;
    int fileLength_ = 0;
    double filePos_ = 0.0;
    double cuePos_ = 0.0;

    static constexpr int kLiveSeconds = 12;
    juce::AudioBuffer<float> live_;
    int liveSize_ = 0;
    int liveWrite_ = 0;
    double liveRead_ = 0.0;
    int liveFilled_ = 0;
    int lastLiveDelay_ = -1;
    bool liveReadPrimed_ = false;

    float brakeEnv_ { 1.0f };
    float currentSpeed_ { 1.0f };
    std::atomic<float> playheadNorm_ { 0.0f };
    std::atomic<float> cueNorm_ { 0.0f };
    std::atomic<float> currentSpeedAtom_ { 1.0f };
    std::atomic<float> brakeEnvAtom_ { 1.0f };
    std::atomic<bool> playing_ { true };
    std::atomic<bool> reversing_ { false };
    std::atomic<bool> braking_ { false };
    std::atomic<bool> spinning_ { false };

    WarmthProcessor warmth_;
    juce::AudioBuffer<float> scratch_;
};

} // namespace slab
