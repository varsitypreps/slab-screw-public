#include "TrackAnalyzer.h"
#include "DspMath.h"
#include <algorithm>
#include <cmath>
#include <numeric>

namespace slab
{
namespace
{
constexpr float kMajorProfile[12] = {
    6.35f, 2.23f, 3.48f, 2.33f, 4.38f, 4.09f, 2.52f, 5.19f, 2.39f, 3.66f, 2.29f, 2.88f
};
constexpr float kMinorProfile[12] = {
    6.33f, 2.68f, 3.52f, 5.38f, 2.60f, 3.53f, 2.54f, 4.75f, 3.98f, 2.69f, 3.34f, 3.17f
};

const char* kNoteNames[12] = { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" };

// Camelot wheel: index by pitch class for major / minor
const char* kCamelotMajor[12] = { "8B", "3B", "10B", "5B", "12B", "7B", "2B", "9B", "4B", "11B", "6B", "1B" };
const char* kCamelotMinor[12] = { "5A", "12A", "7A", "2A", "9A", "4A", "11A", "6A", "1A", "8A", "3A", "10A" };

void toMono (const juce::AudioBuffer<float>& buffer, std::vector<float>& mono)
{
    const int n = buffer.getNumSamples();
    mono.resize (static_cast<size_t> (n));
    const int ch = buffer.getNumChannels();
    for (int i = 0; i < n; ++i)
    {
        float s = 0.0f;
        for (int c = 0; c < ch; ++c)
            s += buffer.getSample (c, i);
        mono[static_cast<size_t> (i)] = ch > 0 ? s / static_cast<float> (ch) : 0.0f;
    }
}

float pearson (const float* a, const float* b, int n)
{
    float ma = 0.0f, mb = 0.0f;
    for (int i = 0; i < n; ++i)
    {
        ma += a[i];
        mb += b[i];
    }
    ma /= static_cast<float> (n);
    mb /= static_cast<float> (n);

    float num = 0.0f, da = 0.0f, db = 0.0f;
    for (int i = 0; i < n; ++i)
    {
        const float xa = a[i] - ma;
        const float xb = b[i] - mb;
        num += xa * xb;
        da += xa * xa;
        db += xb * xb;
    }
    const float den = std::sqrt (da * db);
    return den > 1.0e-12f ? num / den : 0.0f;
}
} // namespace

TrackAnalyzer::TrackAnalyzer()
{
    liveRing_.assign (static_cast<size_t> (kLiveRing), 0.0f);
    liveScratch_.assign (static_cast<size_t> (kLiveRing), 0.0f);
}

void TrackAnalyzer::prepare (double sampleRate)
{
    sampleRate_ = sampleRate > 1.0 ? sampleRate : 44100.0;
    reset();
}

void TrackAnalyzer::reset()
{
    std::fill (liveRing_.begin(), liveRing_.end(), 0.0f);
    liveWrite_.store (0);
}

std::string TrackAnalyzer::keyNameFor (int keyIndex, bool minor)
{
    if (keyIndex < 0 || keyIndex > 11)
        return "--";
    return std::string (kNoteNames[keyIndex]) + (minor ? " min" : " maj");
}

std::string TrackAnalyzer::camelotFor (int keyIndex, bool minor)
{
    if (keyIndex < 0 || keyIndex > 11)
        return "--";
    return minor ? kCamelotMinor[keyIndex] : kCamelotMajor[keyIndex];
}

int TrackAnalyzer::transposeKey (int keyIndex, float pitchPercent)
{
    if (keyIndex < 0)
        return -1;
    const float semis = 12.0f * std::log2 (std::max (0.01f, pitchPercentToRatio (pitchPercent)));
    const int shift = static_cast<int> (std::lround (semis));
    return wrapIndex (keyIndex + shift, 12);
}

AnalysisResult TrackAnalyzer::pitchedResult (const AnalysisResult& in, float pitchPercent)
{
    AnalysisResult out = in;
    if (in.bpm > 1.0f)
        out.bpm = effectiveBpm (in.bpm, pitchPercent);
    if (in.keyIndex >= 0)
    {
        out.keyIndex = transposeKey (in.keyIndex, pitchPercent);
        out.keyName = keyNameFor (out.keyIndex, out.minor);
        out.camelot = camelotFor (out.keyIndex, out.minor);
    }
    return out;
}

float TrackAnalyzer::detectBpmFromMono (const float* samples, int numSamples, double sampleRate)
{
    if (samples == nullptr || numSamples < 2048 || sampleRate < 1000.0)
        return 0.0f;

    const int hop = 256;
    const int frames = numSamples / hop;
    if (frames < 32)
        return 0.0f;

    std::vector<float> onset (static_cast<size_t> (frames), 0.0f);
    float prevEnergy = 0.0f;
    for (int f = 0; f < frames; ++f)
    {
        float energy = 0.0f;
        float hf = 0.0f;
        const int start = f * hop;
        for (int i = 0; i < hop; ++i)
        {
            const float x = samples[start + i];
            energy += x * x;
            if (i > 0)
                hf += std::fabs (x - samples[start + i - 1]);
        }
        energy = std::sqrt (energy / static_cast<float> (hop));
        const float flux = std::max (0.0f, energy - prevEnergy) + 0.15f * hf / static_cast<float> (hop);
        onset[static_cast<size_t> (f)] = flux;
        prevEnergy = energy;
    }

    // Normalize and high-pass the onset envelope.
    float mean = 0.0f;
    for (float v : onset)
        mean += v;
    mean /= static_cast<float> (frames);
    for (float& v : onset)
        v = std::max (0.0f, v - mean * 0.65f);

    const float framesPerSec = static_cast<float> (sampleRate) / static_cast<float> (hop);
    const int minLag = std::max (2, static_cast<int> (std::floor (framesPerSec * 60.0f / 180.0f)));
    const int maxLag = std::min (frames / 2, static_cast<int> (std::ceil (framesPerSec * 60.0f / 60.0f)));
    if (maxLag <= minLag)
        return 0.0f;

    std::vector<float> ac (static_cast<size_t> (maxLag + 1), 0.0f);
    float best = -1.0f;
    int bestLag = minLag;
    for (int lag = minLag; lag <= maxLag; ++lag)
    {
        float sum = 0.0f;
        const int count = frames - lag;
        for (int i = 0; i < count; ++i)
            sum += onset[static_cast<size_t> (i)] * onset[static_cast<size_t> (i + lag)];
        sum /= static_cast<float> (std::max (1, count));
        ac[static_cast<size_t> (lag)] = sum;
        if (sum > best)
        {
            best = sum;
            bestLag = lag;
        }
    }

    // Prefer a lag whose double also has energy (helps 80/90 vs 160/180).
    auto scoreLag = [&] (int lag) -> float
    {
        if (lag < minLag || lag > maxLag)
            return 0.0f;
        float s = ac[static_cast<size_t> (lag)];
        if (lag * 2 <= maxLag)
            s += 0.35f * ac[static_cast<size_t> (lag * 2)];
        if (lag / 2 >= minLag)
            s += 0.15f * ac[static_cast<size_t> (lag / 2)];
        return s;
    };

    float bestScore = scoreLag (bestLag);
    for (int lag = minLag; lag <= maxLag; ++lag)
    {
        const float s = scoreLag (lag);
        if (s > bestScore)
        {
            bestScore = s;
            bestLag = lag;
        }
    }

    // Parabolic interpolation around the peak.
    float lagF = static_cast<float> (bestLag);
    if (bestLag > minLag && bestLag < maxLag)
    {
        const float ym = ac[static_cast<size_t> (bestLag - 1)];
        const float y0 = ac[static_cast<size_t> (bestLag)];
        const float yp = ac[static_cast<size_t> (bestLag + 1)];
        const float denom = ym - 2.0f * y0 + yp;
        if (std::fabs (denom) > 1.0e-12f)
            lagF += 0.5f * (ym - yp) / denom;
    }

    float bpm = 60.0f * framesPerSec / std::max (lagF, 1.0f);

    // Fold into a DJ-friendly 70-160 window when a clear double/half exists.
    while (bpm > 160.0f)
        bpm *= 0.5f;
    while (bpm < 70.0f)
        bpm *= 2.0f;

    return bpm;
}

void TrackAnalyzer::detectKeyFromMono (const float* samples, int numSamples, double sampleRate,
                                       int& keyIndex, bool& minor, float& confidence)
{
    keyIndex = -1;
    minor = false;
    confidence = 0.0f;

    if (samples == nullptr || numSamples < 2048 || sampleRate < 1000.0)
        return;

    constexpr int fftOrder = 12;
    constexpr int fftSize = 1 << fftOrder;
    juce::dsp::FFT fft (fftOrder);
    std::vector<float> fftData (static_cast<size_t> (fftSize * 2), 0.0f);
    std::array<float, 12> chroma {};
    chroma.fill (0.0f);

    const int hop = fftSize / 2;
    int frames = 0;
    for (int start = 0; start + fftSize <= numSamples; start += hop)
    {
        std::fill (fftData.begin(), fftData.end(), 0.0f);
        for (int i = 0; i < fftSize; ++i)
        {
            const float w = 0.5f - 0.5f * std::cos (kTwoPi * static_cast<float> (i) / static_cast<float> (fftSize - 1));
            fftData[static_cast<size_t> (i)] = samples[start + i] * w;
        }
        fft.performFrequencyOnlyForwardTransform (fftData.data());

        for (int bin = 1; bin < fftSize / 2; ++bin)
        {
            const float freq = static_cast<float> (bin) * static_cast<float> (sampleRate) / static_cast<float> (fftSize);
            if (freq < 55.0f || freq > 5000.0f)
                continue;

            const float mag = fftData[static_cast<size_t> (bin)];
            const float midi = 69.0f + 12.0f * std::log2 (freq / 440.0f);
            int pc = static_cast<int> (std::lround (midi)) % 12;
            if (pc < 0)
                pc += 12;
            chroma[static_cast<size_t> (pc)] += mag;
        }
        ++frames;
        if (frames >= 24)
            break;
    }

    float chromaSum = 0.0f;
    for (float v : chroma)
        chromaSum += v;
    if (chromaSum < 1.0e-8f)
        return;
    for (float& v : chroma)
        v /= chromaSum;

    float best = -2.0f;
    int bestKey = 0;
    bool bestMinor = false;

    for (int key = 0; key < 12; ++key)
    {
        float rotated[12];
        for (int i = 0; i < 12; ++i)
            rotated[i] = chroma[static_cast<size_t> ((i + key) % 12)];

        const float maj = pearson (rotated, kMajorProfile, 12);
        const float min = pearson (rotated, kMinorProfile, 12);
        const float majTriad = chroma[static_cast<size_t> (key)]
                             + chroma[static_cast<size_t> ((key + 4) % 12)]
                             + chroma[static_cast<size_t> ((key + 7) % 12)];
        const float minTriad = chroma[static_cast<size_t> (key)]
                             + chroma[static_cast<size_t> ((key + 3) % 12)]
                             + chroma[static_cast<size_t> ((key + 7) % 12)];
        const float majScore = maj + 0.85f * majTriad;
        const float minScore = min + 0.85f * minTriad;
        if (majScore > best)
        {
            best = majScore;
            bestKey = key;
            bestMinor = false;
        }
        if (minScore > best)
        {
            best = minScore;
            bestKey = key;
            bestMinor = true;
        }
    }

    keyIndex = bestKey;
    minor = bestMinor;
    confidence = clamp (0.5f * (best + 1.0f), 0.0f, 1.0f);
}

AnalysisResult TrackAnalyzer::analyzeBuffer (const juce::AudioBuffer<float>& buffer, double fileSampleRate) const
{
    AnalysisResult result;
    std::vector<float> mono;
    toMono (buffer, mono);
    if (mono.size() < 2048)
        return result;

    const double sr = fileSampleRate > 1.0 ? fileSampleRate : sampleRate_;
    result.bpm = detectBpmFromMono (mono.data(), static_cast<int> (mono.size()), sr);
    result.bpmConfidence = result.bpm > 1.0f ? 0.8f : 0.0f;
    detectKeyFromMono (mono.data(), static_cast<int> (mono.size()), sr,
                       result.keyIndex, result.minor, result.keyConfidence);
    result.keyName = keyNameFor (result.keyIndex, result.minor);
    result.camelot = camelotFor (result.keyIndex, result.minor);
    return result;
}

void TrackAnalyzer::pushLiveAudio (const float* left, const float* right, int numSamples) noexcept
{
    int w = liveWrite_.load (std::memory_order_relaxed);
    for (int i = 0; i < numSamples; ++i)
    {
        const float l = left != nullptr ? left[i] : 0.0f;
        const float r = right != nullptr ? right[i] : l;
        liveRing_[static_cast<size_t> (w)] = 0.5f * (l + r);
        if (++w >= kLiveRing)
            w = 0;
    }
    liveWrite_.store (w, std::memory_order_release);
}

AnalysisResult TrackAnalyzer::analyzeLive()
{
    const int w = liveWrite_.load (std::memory_order_acquire);
    for (int i = 0; i < kLiveRing; ++i)
    {
        const int idx = wrapIndex (w + i, kLiveRing);
        liveScratch_[static_cast<size_t> (i)] = liveRing_[static_cast<size_t> (idx)];
    }

    AnalysisResult result;
    result.bpm = detectBpmFromMono (liveScratch_.data(), kLiveRing, sampleRate_);
    result.bpmConfidence = result.bpm > 1.0f ? 0.6f : 0.0f;
    detectKeyFromMono (liveScratch_.data(), kLiveRing, sampleRate_,
                       result.keyIndex, result.minor, result.keyConfidence);
    result.keyName = keyNameFor (result.keyIndex, result.minor);
    result.camelot = camelotFor (result.keyIndex, result.minor);
    return result;
}

} // namespace slab
