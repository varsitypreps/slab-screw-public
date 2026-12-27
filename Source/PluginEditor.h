#pragma once

#include "PluginProcessor.h"
#include "Ui/MeterBar.h"
#include "Ui/SlabLookAndFeel.h"
#include "Ui/VinylPlatter.h"
#include "Ui/WaveformView.h"
#include "Ui/XYPad.h"

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_gui_extra/juce_gui_extra.h>

class SlabScrewEditor : public juce::AudioProcessorEditor,
                        public juce::FileDragAndDropTarget,
                        private juce::Timer
{
public:
    explicit SlabScrewEditor (SlabScrewProcessor&);
    ~SlabScrewEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;

    bool isInterestedInFileDrag (const juce::StringArray& files) override;
    void filesDropped (const juce::StringArray& files, int x, int y) override;

    void applyScale (float scale, bool persist);
    void refreshUi();

private:
    struct DeckUi
    {
        juce::Label title, bpm, key, fileName;
        juce::TextButton live { "LIVE" }, file { "FILE" }, load { "LOAD" };
        juce::TextButton play { "PLAY" }, cue { "CUE" }, stop { "STOP" }, start { "START" }, rev { "REV" };
        juce::TextButton screw { "SCREW" }, sync { "SYNC" }, hostSync { "HOST" }, half { "HALF" };
        slab::WaveformView wave;
        slab::VinylPlatter platter;
        juce::Slider pitch, warmth;
        juce::Label pitchL, warmthL;
        std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> pitchA, warmthA;
        std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> screwA, playA, revA, stopA, startA, syncA, hostA, halfA, fileA;
    };

    struct StripUi
    {
        juce::Slider gain, low, mid, high, filter, volume;
        juce::Label gainL, lowL, midL, highL, filterL, volL, name;
        slab::MeterBar meterL, meterR;
        std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> gainA, lowA, midA, highA, filterA, volA;
    };

    void timerCallback() override;
    void setupDeck (DeckUi& d, int index);
    void setupStrip (StripUi& s, int index);
    void layoutDeck (DeckUi& d, juce::Rectangle<int> area, int index);
    void layoutStrip (StripUi& s, juce::Rectangle<int> area);
    void styleButton (juce::Button& b);
    void styleKnob (juce::Slider& s);
    void styleFader (juce::Slider& s, bool vertical);
    void loadDeckFile (int deck);
    void refreshAnalysis();
    juce::Rectangle<int> scaled (juce::Rectangle<int> r) const;
    int sx (int v) const;

    SlabScrewProcessor& proc_;
    slab::SlabLookAndFeel lnf_;
    float scale_ = 0.75f;
    bool resizing_ = false;
    juce::Point<int> resizeStart_;
    float resizeStartScale_ = 0.75f;

    juce::Label wordmark_, presetL_;
    juce::ComboBox presetBox_, scaleBox_;
    juce::TextButton slotA_ { "A" }, slotB_ { "B" }, copyAB_ { "COPY" }, bypass_ { "BYPASS" };
    juce::TextButton liveGlobal_ { "LIVE" }, fileGlobal_ { "FILE" };
    juce::ComboBox staggerBox_;

    DeckUi decks_[2];
    StripUi strips_[2];

    juce::Slider crossfader_, master_, dryWet_, brake_;
    juce::Label xfL_, masterL_, dryL_, brakeL_, mixerTitle_;
    juce::TextButton curve_ { "SHARP" }, chopA_ { "CHOP A" }, chopB_ { "CHOP B" };
    slab::MeterBar masterMeterL_, masterMeterR_;

    juce::Slider revMix_, revDecay_, revTone_;
    juce::Slider delMix_, delFb_, delFilt_;
    juce::ComboBox delTime_, xyMode_;
    juce::TextButton revOn_ { "IN" }, delOn_ { "IN" }, xyHold_ { "HOLD" };
    juce::TextButton pad18_ { "1/8" }, pad14_ { "1/4" }, pad12_ { "1/2" }, padBar_ { "1 BAR" };
    juce::TextButton masterStop_ { "STOP" }, masterStart_ { "START" }, latch_ { "LATCH" };
    juce::Label fxTitle_, revTitle_, delTitle_, xyTitle_, chopTitle_;
    slab::XYPad xyPad_;

    using SA = juce::AudioProcessorValueTreeState::SliderAttachment;
    using BA = juce::AudioProcessorValueTreeState::ButtonAttachment;
    using CA = juce::AudioProcessorValueTreeState::ComboBoxAttachment;
    std::unique_ptr<SA> crossA_, masterA_, dryA_, brakeA_;
    std::unique_ptr<SA> revMixA_, revDecayA_, revToneA_, delMixA_, delFbA_, delFiltA_;
    std::unique_ptr<BA> bypassA_, chopAA_, chopBA_, revOnA_, delOnA_, xyHoldA_;
    std::unique_ptr<BA> pad18A_, pad14A_, pad12A_, padBarA_, masterStopA_, masterStartA_, latchA_, liveA_;
    std::unique_ptr<CA> curveA_, staggerA_, delTimeA_, xyModeA_;

    std::unique_ptr<juce::FileChooser> chooser_;
    float waveScratch_[SlabScrewProcessor::kWavePoints] {};

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (SlabScrewEditor)
};
