#include "PluginEditor.h"
#include "Dsp/DspMath.h"

namespace
{
constexpr int kW = slab::theme::kBaseWidth;
constexpr int kH = slab::theme::kBaseHeight;
}

SlabScrewEditor::SlabScrewEditor (SlabScrewProcessor& p)
    : AudioProcessorEditor (&p), proc_ (p)
{
    setLookAndFeel (&lnf_);
    setOpaque (true);
    setWantsKeyboardFocus (false);

    wordmark_.setText ("SLAB SCREW", juce::dontSendNotification);
    wordmark_.setFont (lnf_.font (22.0f, true));
    wordmark_.setColour (juce::Label::textColourId, slab::theme::cup);
    addAndMakeVisible (wordmark_);

    int presetCount = 0;
    const auto* presets = slab::factoryPresets (presetCount);
    for (int i = 0; i < presetCount; ++i)
        presetBox_.addItem (presets[i].name, i + 1);
    presetBox_.setSelectedId (1, juce::dontSendNotification);
    presetBox_.onChange = [this]
    {
        proc_.setCurrentProgram (presetBox_.getSelectedItemIndex());
    };
    addAndMakeVisible (presetBox_);

    scaleBox_.addItem ("60%", 1);
    scaleBox_.addItem ("75%", 2);
    scaleBox_.addItem ("85%", 3);
    scaleBox_.addItem ("100%", 4);
    scaleBox_.onChange = [this]
    {
        const int id = scaleBox_.getSelectedId();
        const float s = id == 1 ? 0.60f : id == 2 ? 0.75f : id == 3 ? 0.85f : 1.00f;
        applyScale (s, true);
    };
    addAndMakeVisible (scaleBox_);

    for (auto* b : { &slotA_, &slotB_, &copyAB_, &bypass_, &liveGlobal_, &fileGlobal_ })
    {
        styleButton (*b);
        addAndMakeVisible (*b);
    }
    slotA_.onClick = [this] { proc_.storeCompareSlot (0); proc_.recallCompareSlot (0); };
    slotB_.onClick = [this] { proc_.storeCompareSlot (1); proc_.recallCompareSlot (1); };
    copyAB_.onClick = [this] { proc_.storeCompareSlot (0); proc_.copyCompareSlot (0, 1); };
    bypassA_ = std::make_unique<BA> (proc_.apvts, slab::ParamIDs::bypass, bypass_);
    bypass_.setClickingTogglesState (true);

    liveGlobal_.setClickingTogglesState (true);
    fileGlobal_.setClickingTogglesState (true);
    liveA_ = std::make_unique<BA> (proc_.apvts, slab::ParamIDs::liveMode, liveGlobal_);
    liveGlobal_.onClick = [this]
    {
        if (auto* p = proc_.apvts.getParameter (slab::ParamIDs::liveMode))
            p->setValueNotifyingHost (1.0f);
        fileGlobal_.setToggleState (false, juce::dontSendNotification);
        liveGlobal_.setToggleState (true, juce::dontSendNotification);
    };
    fileGlobal_.onClick = [this]
    {
        if (auto* p = proc_.apvts.getParameter (slab::ParamIDs::liveMode))
            p->setValueNotifyingHost (0.0f);
        liveGlobal_.setToggleState (false, juce::dontSendNotification);
        fileGlobal_.setToggleState (true, juce::dontSendNotification);
    };

    staggerBox_.addItemList ({ "1/4", "1/2", "1 beat", "2 beats" }, 1);
    addAndMakeVisible (staggerBox_);
    staggerA_ = std::make_unique<CA> (proc_.apvts, slab::ParamIDs::stagger, staggerBox_);

    setupDeck (decks_[0], 0);
    setupDeck (decks_[1], 1);
    setupStrip (strips_[0], 0);
    setupStrip (strips_[1], 1);

    mixerTitle_.setText ("DJ SCREW MIXER", juce::dontSendNotification);
    mixerTitle_.setFont (lnf_.font (12.0f, true));
    mixerTitle_.setJustificationType (juce::Justification::centred);
    mixerTitle_.setColour (juce::Label::textColourId, slab::theme::syrup);
    addAndMakeVisible (mixerTitle_);

    styleFader (crossfader_, false);
    styleFader (master_, true);
    styleKnob (dryWet_);
    styleKnob (brake_);
    addAndMakeVisible (crossfader_);
    addAndMakeVisible (master_);
    addAndMakeVisible (dryWet_);
    addAndMakeVisible (brake_);
    crossA_ = std::make_unique<SA> (proc_.apvts, slab::ParamIDs::crossfader, crossfader_);
    masterA_ = std::make_unique<SA> (proc_.apvts, slab::ParamIDs::masterGain, master_);
    dryA_ = std::make_unique<SA> (proc_.apvts, slab::ParamIDs::dryWet, dryWet_);
    brakeA_ = std::make_unique<SA> (proc_.apvts, slab::ParamIDs::brakeTime, brake_);

    auto lab = [this] (juce::Label& l, const juce::String& t)
    {
        l.setText (t, juce::dontSendNotification);
        l.setFont (lnf_.font (10.0f, true));
        l.setJustificationType (juce::Justification::centred);
        l.setColour (juce::Label::textColourId, slab::theme::muted);
        addAndMakeVisible (l);
    };
    lab (xfL_, "CROSSFADER  A  <->  B");
    lab (masterL_, "MASTER");
    lab (dryL_, "DRY/WET");
    lab (brakeL_, "BRAKE");

    styleButton (curve_);
    styleButton (chopA_);
    styleButton (chopB_);
    addAndMakeVisible (curve_);
    addAndMakeVisible (chopA_);
    addAndMakeVisible (chopB_);
    curve_.setClickingTogglesState (true);
    curve_.onClick = [this]
    {
        const bool smooth = curve_.getToggleState();
        curve_.setButtonText (smooth ? "SMOOTH" : "SHARP");
        if (auto* p = proc_.apvts.getParameter (slab::ParamIDs::xfCurve))
            p->setValueNotifyingHost (smooth ? 1.0f : 0.0f);
    };
    chopA_.setClickingTogglesState (true);
    chopB_.setClickingTogglesState (true);
    chopAA_ = std::make_unique<BA> (proc_.apvts, slab::ParamIDs::chopA, chopA_);
    chopBA_ = std::make_unique<BA> (proc_.apvts, slab::ParamIDs::chopB, chopB_);

    addAndMakeVisible (masterMeterL_);
    addAndMakeVisible (masterMeterR_);

    auto addFxKnob = [&] (juce::Slider& s, std::unique_ptr<SA>& att, const char* id)
    {
        styleKnob (s);
        addAndMakeVisible (s);
        att = std::make_unique<SA> (proc_.apvts, id, s);
    };
    addFxKnob (revMix_, revMixA_, slab::ParamIDs::reverbMix);
    addFxKnob (revDecay_, revDecayA_, slab::ParamIDs::reverbDecay);
    addFxKnob (revTone_, revToneA_, slab::ParamIDs::reverbTone);
    addFxKnob (delMix_, delMixA_, slab::ParamIDs::delayMix);
    addFxKnob (delFb_, delFbA_, slab::ParamIDs::delayFeedback);
    addFxKnob (delFilt_, delFiltA_, slab::ParamIDs::delayFilter);

    delTime_.addItemList ({ "1/8", "1/8D", "1/4", "1/2" }, 1);
    xyMode_.addItemList ({ "FILTER + REVERB", "FILTER + DELAY", "REVERB + DELAY", "SCREW + FILTER" }, 1);
    addAndMakeVisible (delTime_);
    addAndMakeVisible (xyMode_);
    delTimeA_ = std::make_unique<CA> (proc_.apvts, slab::ParamIDs::delayTime, delTime_);
    xyModeA_ = std::make_unique<CA> (proc_.apvts, slab::ParamIDs::xyMode, xyMode_);

    for (auto* b : { &revOn_, &delOn_, &xyHold_, &pad18_, &pad14_, &pad12_, &padBar_, &masterStop_, &masterStart_, &latch_ })
    {
        styleButton (*b);
        b->setClickingTogglesState (true);
        addAndMakeVisible (*b);
    }
    revOnA_ = std::make_unique<BA> (proc_.apvts, slab::ParamIDs::reverbOn, revOn_);
    delOnA_ = std::make_unique<BA> (proc_.apvts, slab::ParamIDs::delayOn, delOn_);
    xyHoldA_ = std::make_unique<BA> (proc_.apvts, slab::ParamIDs::xyHold, xyHold_);
    pad18A_ = std::make_unique<BA> (proc_.apvts, slab::ParamIDs::chop18, pad18_);
    pad14A_ = std::make_unique<BA> (proc_.apvts, slab::ParamIDs::chop14, pad14_);
    pad12A_ = std::make_unique<BA> (proc_.apvts, slab::ParamIDs::chop12, pad12_);
    padBarA_ = std::make_unique<BA> (proc_.apvts, slab::ParamIDs::chopBar, padBar_);
    masterStopA_ = std::make_unique<BA> (proc_.apvts, slab::ParamIDs::masterStop, masterStop_);
    masterStartA_ = std::make_unique<BA> (proc_.apvts, slab::ParamIDs::masterStart, masterStart_);
    latchA_ = std::make_unique<BA> (proc_.apvts, slab::ParamIDs::latchPads, latch_);

    lab (fxTitle_, "FX BAY");
    lab (revTitle_, "HOUSTON HALL");
    lab (delTitle_, "THROW DELAY");
    lab (xyTitle_, "XY PERFORMANCE");
    lab (chopTitle_, "CHOP / BRAKE");
    fxTitle_.setColour (juce::Label::textColourId, slab::theme::syrup);

    addAndMakeVisible (xyPad_);
    xyPad_.onChange = [this] (float x, float y, bool)
    {
        if (auto* px = proc_.apvts.getParameter (slab::ParamIDs::xyX))
            px->setValueNotifyingHost (x);
        if (auto* py = proc_.apvts.getParameter (slab::ParamIDs::xyY))
            py->setValueNotifyingHost (y);
    };

    scale_ = proc_.loadUiScale();
    if (std::abs (scale_ - 0.60f) < 0.02f) scaleBox_.setSelectedId (1, juce::dontSendNotification);
    else if (std::abs (scale_ - 0.85f) < 0.02f) scaleBox_.setSelectedId (3, juce::dontSendNotification);
    else if (std::abs (scale_ - 1.00f) < 0.02f) scaleBox_.setSelectedId (4, juce::dontSendNotification);
    else scaleBox_.setSelectedId (2, juce::dontSendNotification);

    setResizable (false, false);
    applyScale (scale_, false);
    startTimerHz (30);
}

SlabScrewEditor::~SlabScrewEditor()
{
    stopTimer();
    setLookAndFeel (nullptr);
}

void SlabScrewEditor::styleButton (juce::Button& b)
{
    b.setColour (juce::TextButton::buttonColourId, slab::theme::chassisHi);
}

void SlabScrewEditor::styleKnob (juce::Slider& s)
{
    s.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
    s.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
}

void SlabScrewEditor::styleFader (juce::Slider& s, bool vertical)
{
    s.setSliderStyle (vertical ? juce::Slider::LinearVertical : juce::Slider::LinearHorizontal);
    s.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
}

void SlabScrewEditor::setupDeck (DeckUi& d, int index)
{
    const bool a = index == 0;
    d.title.setText (a ? "DECK A" : "DECK B", juce::dontSendNotification);
    d.title.setFont (lnf_.font (14.0f, true));
    d.title.setColour (juce::Label::textColourId, slab::theme::syrup);
    d.bpm.setFont (lnf_.font (13.0f, true));
    d.bpm.setColour (juce::Label::textColourId, slab::theme::cup);
    d.key.setFont (lnf_.font (12.0f));
    d.key.setColour (juce::Label::textColourId, slab::theme::syrupGlow);
    d.fileName.setFont (lnf_.font (10.0f));
    d.fileName.setColour (juce::Label::textColourId, slab::theme::muted);
    d.bpm.setText ("-- BPM", juce::dontSendNotification);
    d.key.setText ("--", juce::dontSendNotification);
    d.fileName.setText ("Live track", juce::dontSendNotification);

    for (auto* l : { &d.title, &d.bpm, &d.key, &d.fileName, &d.pitchL, &d.warmthL })
        addAndMakeVisible (*l);

    d.pitchL.setText ("PITCH", juce::dontSendNotification);
    d.warmthL.setText ("WARMTH", juce::dontSendNotification);
    d.pitchL.setFont (lnf_.font (9.5f, true));
    d.warmthL.setFont (lnf_.font (9.5f, true));
    d.pitchL.setColour (juce::Label::textColourId, slab::theme::muted);
    d.warmthL.setColour (juce::Label::textColourId, slab::theme::muted);
    d.pitchL.setJustificationType (juce::Justification::centred);
    d.warmthL.setJustificationType (juce::Justification::centred);

    for (auto* b : { &d.live, &d.file, &d.load, &d.play, &d.cue, &d.stop, &d.start, &d.rev, &d.screw, &d.sync, &d.hostSync, &d.half })
    {
        styleButton (*b);
        b->setClickingTogglesState (true);
        addAndMakeVisible (*b);
    }
    d.load.setClickingTogglesState (false);
    d.cue.setClickingTogglesState (false);
    d.load.onClick = [this, index] { loadDeckFile (index); };
    d.cue.onClick = [this, index] { proc_.cueDeck (index); };
    d.live.onClick = [this, index, a]
    {
        if (auto* p = proc_.apvts.getParameter (a ? slab::ParamIDs::fileModeA : slab::ParamIDs::fileModeB))
            p->setValueNotifyingHost (0.0f);
        decks_[index].file.setToggleState (false, juce::dontSendNotification);
        decks_[index].live.setToggleState (true, juce::dontSendNotification);
    };
    d.file.onClick = [this, index, a]
    {
        if (auto* p = proc_.apvts.getParameter (a ? slab::ParamIDs::fileModeA : slab::ParamIDs::fileModeB))
            p->setValueNotifyingHost (1.0f);
        decks_[index].live.setToggleState (false, juce::dontSendNotification);
        decks_[index].file.setToggleState (true, juce::dontSendNotification);
    };

    d.fileA = std::make_unique<BA> (proc_.apvts, a ? slab::ParamIDs::fileModeA : slab::ParamIDs::fileModeB, d.file);
    d.playA = std::make_unique<BA> (proc_.apvts, a ? slab::ParamIDs::playA : slab::ParamIDs::playB, d.play);
    d.revA = std::make_unique<BA> (proc_.apvts, a ? slab::ParamIDs::reverseA : slab::ParamIDs::reverseB, d.rev);
    d.stopA = std::make_unique<BA> (proc_.apvts, a ? slab::ParamIDs::stopA : slab::ParamIDs::stopB, d.stop);
    d.startA = std::make_unique<BA> (proc_.apvts, a ? slab::ParamIDs::startA : slab::ParamIDs::startB, d.start);
    d.screwA = std::make_unique<BA> (proc_.apvts, a ? slab::ParamIDs::screwA : slab::ParamIDs::screwB, d.screw);
    d.syncA = std::make_unique<BA> (proc_.apvts, a ? slab::ParamIDs::syncA : slab::ParamIDs::syncB, d.sync);
    d.hostA = std::make_unique<BA> (proc_.apvts, a ? slab::ParamIDs::hostSyncA : slab::ParamIDs::hostSyncB, d.hostSync);
    d.halfA = std::make_unique<BA> (proc_.apvts, a ? slab::ParamIDs::hostHalfA : slab::ParamIDs::hostHalfB, d.half);

    styleFader (d.pitch, true);
    styleKnob (d.warmth);
    d.pitch.setRange (-30.0, 12.0, 0.01);
    addAndMakeVisible (d.pitch);
    addAndMakeVisible (d.warmth);
    d.pitchA = std::make_unique<SA> (proc_.apvts, a ? slab::ParamIDs::pitchA : slab::ParamIDs::pitchB, d.pitch);
    d.warmthA = std::make_unique<SA> (proc_.apvts, a ? slab::ParamIDs::warmthA : slab::ParamIDs::warmthB, d.warmth);

    d.platter.setDeckLabel (a ? "A" : "B");
    d.platter.onScratch = [this, index] (float delta) { proc_.scratchDeck (index, delta); };
    d.wave.onSeek = [this, index] (float pos) { proc_.seekDeck (index, pos); };
    addAndMakeVisible (d.wave);
    addAndMakeVisible (d.platter);
}

void SlabScrewEditor::setupStrip (StripUi& s, int index)
{
    const bool a = index == 0;
    s.name.setText (a ? "CH A" : "CH B", juce::dontSendNotification);
    s.name.setFont (lnf_.font (11.0f, true));
    s.name.setColour (juce::Label::textColourId, slab::theme::cup);
    s.name.setJustificationType (juce::Justification::centred);
    addAndMakeVisible (s.name);

    auto addK = [&] (juce::Slider& sl, juce::Label& lab, const juce::String& text,
                     std::unique_ptr<SA>& att, const char* id)
    {
        styleKnob (sl);
        addAndMakeVisible (sl);
        lab.setText (text, juce::dontSendNotification);
        lab.setFont (lnf_.font (9.0f, true));
        lab.setJustificationType (juce::Justification::centred);
        lab.setColour (juce::Label::textColourId, slab::theme::muted);
        addAndMakeVisible (lab);
        att = std::make_unique<SA> (proc_.apvts, id, sl);
    };

    addK (s.gain, s.gainL, "GAIN", s.gainA, a ? slab::ParamIDs::gainA : slab::ParamIDs::gainB);
    addK (s.low, s.lowL, "LOW", s.lowA, a ? slab::ParamIDs::eqLowA : slab::ParamIDs::eqLowB);
    addK (s.mid, s.midL, "MID", s.midA, a ? slab::ParamIDs::eqMidA : slab::ParamIDs::eqMidB);
    addK (s.high, s.highL, "HIGH", s.highA, a ? slab::ParamIDs::eqHighA : slab::ParamIDs::eqHighB);
    addK (s.filter, s.filterL, "FILTER", s.filterA, a ? slab::ParamIDs::filterA : slab::ParamIDs::filterB);
    styleFader (s.volume, true);
    addAndMakeVisible (s.volume);
    s.volL.setText ("VOL", juce::dontSendNotification);
    s.volL.setFont (lnf_.font (9.0f, true));
    s.volL.setJustificationType (juce::Justification::centred);
    s.volL.setColour (juce::Label::textColourId, slab::theme::muted);
    addAndMakeVisible (s.volL);
    s.volA = std::make_unique<SA> (proc_.apvts, a ? slab::ParamIDs::volumeA : slab::ParamIDs::volumeB, s.volume);
    addAndMakeVisible (s.meterL);
    addAndMakeVisible (s.meterR);
}

int SlabScrewEditor::sx (int v) const
{
    return juce::roundToInt (static_cast<float> (v) * scale_);
}

juce::Rectangle<int> SlabScrewEditor::scaled (juce::Rectangle<int> r) const
{
    return { sx (r.getX()), sx (r.getY()), sx (r.getWidth()), sx (r.getHeight()) };
}

void SlabScrewEditor::applyScale (float scale, bool persist)
{
    scale_ = juce::jlimit (0.60f, 1.25f, scale);
    setSize (sx (kW), sx (kH));
    if (persist)
        proc_.saveUiScale (scale_);
    resized();
}

void SlabScrewEditor::layoutDeck (DeckUi& d, juce::Rectangle<int> area, int)
{
    auto r = area.reduced (sx (10));
    auto top = r.removeFromTop (sx (24));
    d.title.setBounds (top.removeFromLeft (sx (72)));
    d.live.setBounds (top.removeFromLeft (sx (46)).reduced (1));
    d.file.setBounds (top.removeFromLeft (sx (46)).reduced (1));
    d.load.setBounds (top.removeFromLeft (sx (50)).reduced (1));
    d.fileName.setBounds (top.reduced (sx (4), 0));

    d.wave.setBounds (r.removeFromTop (sx (58)).reduced (0, sx (2)));
    auto meta = r.removeFromTop (sx (20));
    d.bpm.setBounds (meta.removeFromLeft (meta.getWidth() / 2));
    d.key.setBounds (meta);

    auto transport = r.removeFromBottom (sx (28));
    const int bw = transport.getWidth() / 5;
    d.play.setBounds (transport.removeFromLeft (bw).reduced (1));
    d.cue.setBounds (transport.removeFromLeft (bw).reduced (1));
    d.stop.setBounds (transport.removeFromLeft (bw).reduced (1));
    d.start.setBounds (transport.removeFromLeft (bw).reduced (1));
    d.rev.setBounds (transport.reduced (1));

    auto syncRow = r.removeFromBottom (sx (26));
    const int sw = syncRow.getWidth() / 4;
    d.screw.setBounds (syncRow.removeFromLeft (sw).reduced (1));
    d.sync.setBounds (syncRow.removeFromLeft (sw).reduced (1));
    d.hostSync.setBounds (syncRow.removeFromLeft (sw).reduced (1));
    d.half.setBounds (syncRow.reduced (1));

    auto side = r.removeFromRight (sx (78));
    d.pitchL.setBounds (side.removeFromTop (sx (14)));
    auto pitchArea = side.removeFromTop (side.getHeight() - sx (78));
    d.pitch.setBounds (pitchArea.removeFromRight (sx (34)).withX (pitchArea.getCentreX() - sx (16)));
    d.warmth.setBounds (side.removeFromTop (sx (60)).reduced (sx (8), 0));
    d.warmthL.setBounds (side.removeFromTop (sx (14)));
    d.platter.setBounds (r.reduced (sx (2)));
}

void SlabScrewEditor::layoutStrip (StripUi& s, juce::Rectangle<int> area)
{
    auto r = area.reduced (sx (6), sx (2));
    s.name.setBounds (r.removeFromTop (sx (16)));

    auto meters = r.removeFromRight (sx (16));
    s.meterL.setBounds (meters.removeFromLeft (sx (7)).reduced (0, sx (8)));
    s.meterR.setBounds (meters.reduced (0, sx (8)));

    r.removeFromRight (sx (4));
    auto vol = r.removeFromRight (sx (28));
    s.volL.setBounds (vol.removeFromBottom (sx (12)));
    s.volume.setBounds (vol.reduced (sx (3), 0));

    const int cellH = r.getHeight() / 5;
    auto placeFixed = [&] (juce::Slider& k, juce::Label& l)
    {
        auto cell = r.removeFromTop (cellH);
        l.setBounds (cell.removeFromBottom (sx (12)));
        k.setBounds (cell.reduced (sx (10), sx (1)));
    };
    placeFixed (s.gain, s.gainL);
    placeFixed (s.low, s.lowL);
    placeFixed (s.mid, s.midL);
    placeFixed (s.high, s.highL);
    placeFixed (s.filter, s.filterL);
}

void SlabScrewEditor::resized()
{
    wordmark_.setBounds (sx (56), sx (12), sx (190), sx (32));
    presetBox_.setBounds (sx (258), sx (14), sx (176), sx (26));
    slotA_.setBounds (sx (444), sx (14), sx (32), sx (26));
    slotB_.setBounds (sx (480), sx (14), sx (32), sx (26));
    copyAB_.setBounds (sx (516), sx (14), sx (54), sx (26));
    bypass_.setBounds (sx (578), sx (14), sx (72), sx (26));
    liveGlobal_.setBounds (sx (662), sx (14), sx (52), sx (26));
    fileGlobal_.setBounds (sx (718), sx (14), sx (52), sx (26));
    staggerBox_.setBounds (sx (778), sx (14), sx (108), sx (26));
    scaleBox_.setBounds (getWidth() - sx (96), sx (14), sx (80), sx (26));

    const int margin = sx (10);
    const int gap = sx (8);
    const int bodyY = sx (64);
    const int bodyH = sx (548);
    const int deckW = sx (448);
    const int mixX = margin + deckW + gap;
    const int mixW = getWidth() - margin * 2 - deckW * 2 - gap * 2;
    const int deckBX = mixX + mixW + gap;

    layoutDeck (decks_[0], { margin, bodyY, deckW, bodyH }, 0);
    layoutDeck (decks_[1], { deckBX, bodyY, deckW, bodyH }, 1);

    auto mixer = juce::Rectangle<int> (mixX, bodyY, mixW, bodyH).reduced (sx (8), sx (6));
    mixerTitle_.setBounds (mixer.removeFromTop (sx (18)));
    auto strips = mixer.removeFromTop (sx (318));
    layoutStrip (strips_[0], strips.removeFromLeft (strips.getWidth() / 2));
    layoutStrip (strips_[1], strips);

    xfL_.setBounds (mixer.removeFromTop (sx (16)));
    crossfader_.setBounds (mixer.removeFromTop (sx (36)).reduced (sx (4), 0));
    auto xfBtns = mixer.removeFromTop (sx (26));
    const int xb = xfBtns.getWidth() / 3;
    curve_.setBounds (xfBtns.removeFromLeft (xb).reduced (2));
    chopA_.setBounds (xfBtns.removeFromLeft (xb).reduced (2));
    chopB_.setBounds (xfBtns.reduced (2));

    auto masterRow = mixer.reduced (sx (4), sx (4));
    auto masterCol = masterRow.removeFromLeft (sx (78));
    masterL_.setBounds (masterCol.removeFromTop (sx (14)));
    auto masterBody = masterCol;
    master_.setBounds (masterBody.removeFromLeft (sx (28)));
    masterMeterL_.setBounds (masterBody.removeFromLeft (sx (8)).reduced (1, sx (6)));
    masterMeterR_.setBounds (masterBody.removeFromLeft (sx (8)).reduced (1, sx (6)));

    auto dryCol = masterRow.removeFromLeft (masterRow.getWidth() / 2);
    dryL_.setBounds (dryCol.removeFromTop (sx (14)));
    dryWet_.setBounds (dryCol.withSizeKeepingCentre (sx (58), sx (58)));
    brakeL_.setBounds (masterRow.removeFromTop (sx (14)));
    brake_.setBounds (masterRow.withSizeKeepingCentre (sx (58), sx (58)));

    auto fx = juce::Rectangle<int> (margin, sx (620), getWidth() - margin * 2, getHeight() - sx (630));
    fxTitle_.setBounds (fx.removeFromTop (sx (16)));
    auto cols = fx.reduced (sx (8), sx (4));
    const int colW = cols.getWidth() / 4;
    auto rev = cols.removeFromLeft (colW).reduced (sx (6), 0);
    auto del = cols.removeFromLeft (colW).reduced (sx (6), 0);
    auto xy = cols.removeFromLeft (colW).reduced (sx (6), 0);
    auto pads = cols.reduced (sx (6), 0);

    auto revHead = rev.removeFromTop (sx (22));
    revOn_.setBounds (revHead.removeFromRight (sx (40)).reduced (1));
    revTitle_.setBounds (revHead);
    auto rk = rev.removeFromTop (sx (96));
    const int rkw = rk.getWidth() / 3;
    revMix_.setBounds (rk.removeFromLeft (rkw).reduced (sx (4)));
    revDecay_.setBounds (rk.removeFromLeft (rkw).reduced (sx (4)));
    revTone_.setBounds (rk.reduced (sx (4)));

    auto delHead = del.removeFromTop (sx (22));
    delOn_.setBounds (delHead.removeFromRight (sx (40)).reduced (1));
    delTitle_.setBounds (delHead);
    delTime_.setBounds (del.removeFromTop (sx (24)).reduced (sx (2), 0));
    auto dk = del.removeFromTop (sx (88));
    const int dkw = dk.getWidth() / 3;
    delMix_.setBounds (dk.removeFromLeft (dkw).reduced (sx (4)));
    delFb_.setBounds (dk.removeFromLeft (dkw).reduced (sx (4)));
    delFilt_.setBounds (dk.reduced (sx (4)));

    xyTitle_.setBounds (xy.removeFromTop (sx (18)));
    auto xyTop = xy.removeFromTop (sx (24));
    xyHold_.setBounds (xyTop.removeFromRight (sx (56)).reduced (1));
    xyMode_.setBounds (xyTop.reduced (1));
    xyPad_.setBounds (xy.reduced (sx (2)));

    chopTitle_.setBounds (pads.removeFromTop (sx (18)));
    auto padRow = pads.removeFromTop (sx (40));
    const int pw = padRow.getWidth() / 4;
    pad18_.setBounds (padRow.removeFromLeft (pw).reduced (2));
    pad14_.setBounds (padRow.removeFromLeft (pw).reduced (2));
    pad12_.setBounds (padRow.removeFromLeft (pw).reduced (2));
    padBar_.setBounds (padRow.reduced (2));
    auto br = pads.removeFromTop (sx (34));
    masterStop_.setBounds (br.removeFromLeft (br.getWidth() / 3).reduced (2));
    masterStart_.setBounds (br.removeFromLeft (br.getWidth() / 2).reduced (2));
    latch_.setBounds (br.reduced (2));
}

void SlabScrewEditor::paint (juce::Graphics& g)
{
    slab::theme::fillChassis (g, getLocalBounds().toFloat());

    auto header = getLocalBounds().removeFromTop (sx (56)).toFloat();
    g.setColour (slab::theme::chassisHi);
    g.fillRect (header);
    g.setColour (slab::theme::syrup.withAlpha (0.35f));
    g.fillRect (header.removeFromBottom (2.0f));

    slab::theme::drawDoubleCup (g, juce::Rectangle<float> (static_cast<float> (sx (10)), static_cast<float> (sx (8)),
                                                           static_cast<float> (sx (42)), static_cast<float> (sx (40))),
                                slab::theme::cup, slab::theme::syrupHot);

    const int margin = sx (10);
    const int gap = sx (8);
    const int bodyY = sx (64);
    const int bodyH = sx (548);
    const int deckW = sx (448);
    const int mixX = margin + deckW + gap;
    const int mixW = getWidth() - margin * 2 - deckW * 2 - gap * 2;
    const int deckBX = mixX + mixW + gap;

    slab::theme::drawPanel (g, juce::Rectangle<float> (static_cast<float> (margin), static_cast<float> (bodyY),
                                                      static_cast<float> (deckW), static_cast<float> (bodyH)), 8.0f);
    slab::theme::drawPanel (g, juce::Rectangle<float> (static_cast<float> (mixX), static_cast<float> (bodyY),
                                                      static_cast<float> (mixW), static_cast<float> (bodyH)), 8.0f);
    slab::theme::drawPanel (g, juce::Rectangle<float> (static_cast<float> (deckBX), static_cast<float> (bodyY),
                                                      static_cast<float> (deckW), static_cast<float> (bodyH)), 8.0f);
    slab::theme::drawPanel (g, juce::Rectangle<float> (static_cast<float> (margin), static_cast<float> (sx (620)),
                                                      static_cast<float> (getWidth() - margin * 2),
                                                      static_cast<float> (getHeight() - sx (630))), 8.0f);

    // resize grip
    g.setColour (slab::theme::syrup.withAlpha (0.7f));
    const int gx = getWidth() - sx (16);
    const int gy = getHeight() - sx (16);
    for (int i = 0; i < 3; ++i)
        g.drawLine (static_cast<float> (gx + i * 4), static_cast<float> (getHeight() - 6),
                    static_cast<float> (getWidth() - 6), static_cast<float> (gy + i * 4), 1.2f);
}

void SlabScrewEditor::refreshUi()
{
    timerCallback();
}

void SlabScrewEditor::timerCallback()
{
    const double dt = 1.0 / 30.0;
    for (int i = 0; i < 2; ++i)
    {
        decks_[i].platter.setSpeed (proc_.deckSpeed (i));
        decks_[i].platter.setPlayhead (proc_.deckPlayhead (i));
        decks_[i].platter.tick (dt);
        proc_.copyDeckWaveform (i, waveScratch_, SlabScrewProcessor::kWavePoints);
        const bool live = proc_.apvts.getRawParameterValue (i == 0 ? slab::ParamIDs::fileModeA : slab::ParamIDs::fileModeB)->load() < 0.5f
                          && proc_.apvts.getRawParameterValue (slab::ParamIDs::liveMode)->load() >= 0.5f;
        decks_[i].wave.setLiveMode (live);
        decks_[i].wave.setWaveform (waveScratch_, SlabScrewProcessor::kWavePoints, live);
        decks_[i].wave.setPlayhead (proc_.deckPlayhead (i));
        decks_[i].fileName.setText (proc_.deckHasFile (i) ? proc_.loadedFileName (i) : (live ? "Live track" : "Drop a file"),
                                    juce::dontSendNotification);
        decks_[i].live.setToggleState (proc_.apvts.getRawParameterValue (i == 0 ? slab::ParamIDs::fileModeA : slab::ParamIDs::fileModeB)->load() < 0.5f,
                                       juce::dontSendNotification);
    }

    refreshAnalysis();
    strips_[0].meterL.setLevel (proc_.deckMeter (0, 0));
    strips_[0].meterR.setLevel (proc_.deckMeter (0, 1));
    strips_[1].meterL.setLevel (proc_.deckMeter (1, 0));
    strips_[1].meterR.setLevel (proc_.deckMeter (1, 1));
    masterMeterL_.setLevel (proc_.masterMeter (0));
    masterMeterR_.setLevel (proc_.masterMeter (1));

    const bool smooth = proc_.apvts.getRawParameterValue (slab::ParamIDs::xfCurve)->load() >= 0.5f;
    curve_.setToggleState (smooth, juce::dontSendNotification);
    curve_.setButtonText (smooth ? "SMOOTH" : "SHARP");
    const bool live = proc_.apvts.getRawParameterValue (slab::ParamIDs::liveMode)->load() >= 0.5f;
    liveGlobal_.setToggleState (live, juce::dontSendNotification);
    fileGlobal_.setToggleState (! live, juce::dontSendNotification);
}

void SlabScrewEditor::refreshAnalysis()
{
    for (int i = 0; i < 2; ++i)
    {
        const auto a = proc_.deckAnalysis (i);
        decks_[i].bpm.setText (juce::String (a.bpm, 1) + " BPM", juce::dontSendNotification);
        const auto key = a.keyIndex >= 0 ? juce::String (a.keyName) + "  ·  " + juce::String (a.camelot) : juce::String ("--");
        decks_[i].key.setText (key, juce::dontSendNotification);
    }
}

void SlabScrewEditor::loadDeckFile (int deck)
{
    chooser_ = std::make_unique<juce::FileChooser> ("Load deck audio", juce::File(),
                                                    "*.wav;*.aiff;*.aif;*.mp3;*.flac");
    chooser_->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles,
                           [this, deck] (const juce::FileChooser& fc)
                           {
                               auto f = fc.getResult();
                               if (f.existsAsFile())
                                   proc_.loadFileForDeck (deck, f);
                           });
}

bool SlabScrewEditor::isInterestedInFileDrag (const juce::StringArray& files)
{
    for (auto& f : files)
        if (f.endsWithIgnoreCase (".wav") || f.endsWithIgnoreCase (".aiff") || f.endsWithIgnoreCase (".aif")
            || f.endsWithIgnoreCase (".mp3") || f.endsWithIgnoreCase (".flac"))
            return true;
    return false;
}

void SlabScrewEditor::filesDropped (const juce::StringArray& files, int x, int)
{
    if (files.isEmpty())
        return;
    const int deck = x < getWidth() / 2 ? 0 : 1;
    proc_.loadFileForDeck (deck, juce::File (files[0]));
}

void SlabScrewEditor::mouseDown (const juce::MouseEvent& e)
{
    if (e.x > getWidth() - sx (22) && e.y > getHeight() - sx (22))
    {
        resizing_ = true;
        resizeStart_ = e.getScreenPosition();
        resizeStartScale_ = scale_;
    }
}

void SlabScrewEditor::mouseDrag (const juce::MouseEvent& e)
{
    if (! resizing_)
        return;
    const auto delta = e.getScreenPosition() - resizeStart_;
    const float next = juce::jlimit (0.60f, 1.25f, resizeStartScale_ + static_cast<float> (delta.x) / static_cast<float> (kW));
    applyScale (next, false);
}

void SlabScrewEditor::mouseUp (const juce::MouseEvent&)
{
    if (! resizing_)
        return;
    resizing_ = false;
    // snap to nearest preset
    const float snaps[] = { 0.60f, 0.75f, 0.85f, 1.00f, 1.25f };
    float best = snaps[0];
    for (float s : snaps)
        if (std::abs (s - scale_) < std::abs (best - scale_))
            best = s;
    applyScale (best, true);
    if (std::abs (best - 0.60f) < 0.01f) scaleBox_.setSelectedId (1, juce::dontSendNotification);
    else if (std::abs (best - 0.75f) < 0.01f) scaleBox_.setSelectedId (2, juce::dontSendNotification);
    else if (std::abs (best - 0.85f) < 0.01f) scaleBox_.setSelectedId (3, juce::dontSendNotification);
    else scaleBox_.setSelectedId (4, juce::dontSendNotification);
}
