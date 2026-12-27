#pragma once

#include <juce_audio_basics/juce_audio_basics.h>
#include <juce_dsp/juce_dsp.h>
#include <array>
#include <atomic>
#include <string>
#include <vector>

namespace slab
{

struct AnalysisResult
{
    float bpm = 0.0f;
    float bpmConfidence = 0.0f;
    int keyIndex = -1;      // 0 = C ... 11 = B
    bool minor = false;
    float keyConfidence = 0.0f;
    std::string keyName;    // e.g. "G min"
    std::string camelot;    // e.g. "6A"
};

class TrackAnalyzer
{
public:
    TrackAnalyzer();

    void prepare (double sampleRate);
    void reset();

    /** Offline analysis of a loaded file. Safe to call from a background thread. */
    AnalysisResult analyzeBuffer (const juce::AudioBuffer<float>& buffer, double fileSampleRate) const;

    /** Push live audio from the audio thread (lock-free copy into a ring). */
    void pushLiveAudio (const float* left, const float* right, int numSamples) noexcept;

    /** Run a live estimate from the ring. Call from a background / message thread. */
    AnalysisResult analyzeLive();

    static std::string keyNameFor (int keyIndex, bool minor);
    static std::string camelotFor (int keyIndex, bool minor);
    static int transposeKey (int keyIndex, float pitchPercent);
    static AnalysisResult pitchedResult (const AnalysisResult& in, float pitchPercent);

    static float detectBpmFromMono (const float* samples, int numSamples, double sampleRate);
    static void detectKeyFromMono (const float* samples, int numSamples, double sampleRate,
                                   int& keyIndex, bool& minor, float& confidence);

private:
    double sampleRate_ = 44100.0;
    static constexpr int kLiveRing = 1 << 16;
    std::vector<float> liveRing_;
    std::atomic<int> liveWrite_ { 0 };
    std::vector<float> liveScratch_;
};

} // namespace slab
