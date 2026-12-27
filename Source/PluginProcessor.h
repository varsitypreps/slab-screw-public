#pragma once

#include "Parameters.h"
#include "Dsp/DeckEngine.h"
#include "Dsp/Effects.h"
#include "Dsp/Mixer.h"
#include "Dsp/TrackAnalyzer.h"

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_audio_formats/juce_audio_formats.h>
#include <juce_data_structures/juce_data_structures.h>
#include <array>
#include <atomic>

class SlabScrewProcessor : public juce::AudioProcessor,
                           private juce::Thread,
                           private juce::AudioProcessorValueTreeState::Listener
{
public:
    SlabScrewProcessor();
    ~SlabScrewProcessor() override;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return JucePlugin_Name; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 4.0; }

    int getNumPrograms() override { return 6; }
    int getCurrentProgram() override { return currentProgram_; }
    void setCurrentProgram (int index) override;
    const juce::String getProgramName (int index) override;
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    juce::AudioProcessorValueTreeState apvts;

    bool loadFileForDeck (int deck, const juce::File& file);
    juce::String loadedFileName (int deck) const;
    bool deckHasFile (int deck) const;

    void cueDeck (int deck);
    void seekDeck (int deck, float pos01);
    void scratchDeck (int deck, float deltaNormalized);

    float deckPlayhead (int deck) const;
    float deckSpeed (int deck) const;
    float deckBrake (int deck) const;
    void copyDeckWaveform (int deck, float* dest, int numPoints) const;

    slab::AnalysisResult deckAnalysis (int deck) const;
    float hostBpm() const noexcept { return hostBpm_.load(); }
    float deckMeter (int deck, int channel) const;
    float masterMeter (int channel) const;

    void storeCompareSlot (int slot);
    void recallCompareSlot (int slot);
    void copyCompareSlot (int from, int to);

    float loadUiScale() const;
    void saveUiScale (float scale);

    static constexpr int kWavePoints = 256;

private:
    void run() override;
    void parameterChanged (const juce::String& parameterID, float newValue) override;
    void pullParams();
    void handleTransportTriggers();
    void applySyncLogic();
    float raw (const char* id) const;
    bool rawBool (const char* id) const;
    int rawChoice (const char* id) const;
    void setFloatParam (const char* id, float value);

    slab::DeckEngine decks_[2];
    slab::DjMixer mixer_;
    slab::SyrupReverb reverb_;
    slab::ThrowDelay delay_;
    slab::BeatRepeat beatRepeat_;
    slab::TrackAnalyzer analyzers_[2];
    slab::DeckTransport transports_[2];

    juce::AudioFormatManager formats_;
    juce::AudioBuffer<float> deckBuf_[2];
    juce::AudioBuffer<float> dryCopy_;
    juce::String fileNames_[2];
    juce::File loadedFiles_[2];

    mutable juce::CriticalSection analysisLock_;
    slab::AnalysisResult analysis_[2];
    std::atomic<bool> fileAnalysisPending_[2] { false, false };
    std::atomic<int> liveAnalysisCountdown_ { 0 };

    std::atomic<float> hostBpm_ { 90.0f };
    std::atomic<float> meters_[6] {};
    std::atomic<bool> lastStop_[2] { false, false };
    std::atomic<bool> lastStart_[2] { false, false };
    std::atomic<bool> lastMasterStop_ { false };
    std::atomic<bool> lastMasterStart_ { false };
    std::atomic<bool> lastChop_[4] { false, false, false, false };
    std::atomic<bool> lastSync_[2] { false, false };

    juce::ValueTree compareSlots_[2];
    int currentProgram_ = 0;
    double sampleRate_ = 44100.0;
    bool prepared_ = false;

    std::unique_ptr<juce::PropertiesFile> props_;
    void openProperties();

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (SlabScrewProcessor)
};
