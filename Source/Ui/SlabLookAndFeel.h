#pragma once

#include "Theme.h"
#include <juce_gui_basics/juce_gui_basics.h>

namespace slab
{

class SlabLookAndFeel : public juce::LookAndFeel_V4
{
public:
    SlabLookAndFeel();

    juce::Typeface::Ptr regular() const { return regular_; }
    juce::Typeface::Ptr medium() const { return medium_; }
    juce::Typeface::Ptr semibold() const { return semibold_; }

    juce::Font font (float height, bool semi = false) const;
    juce::Font getLabelFont (juce::Label&) override;
    juce::Font getComboBoxFont (juce::ComboBox&) override;
    juce::Font getTextButtonFont (juce::TextButton&, int) override;
    juce::Font getPopupMenuFont() override;

    void drawRotarySlider (juce::Graphics&, int x, int y, int w, int h,
                           float sliderPos, float startAngle, float endAngle,
                           juce::Slider&) override;
    void drawLinearSlider (juce::Graphics&, int x, int y, int w, int h,
                           float sliderPos, float minSliderPos, float maxSliderPos,
                           juce::Slider::SliderStyle, juce::Slider&) override;
    void drawButtonBackground (juce::Graphics&, juce::Button&, const juce::Colour&,
                               bool highlighted, bool down) override;
    void drawButtonText (juce::Graphics&, juce::TextButton&, bool, bool) override;
    void drawComboBox (juce::Graphics&, int width, int height, bool isButtonDown,
                       int buttonX, int buttonY, int buttonW, int buttonH, juce::ComboBox&) override;
    void drawPopupMenuBackground (juce::Graphics&, int, int) override;
    void drawToggleButton (juce::Graphics&, juce::ToggleButton&, bool, bool) override;

private:
    juce::Typeface::Ptr regular_, medium_, semibold_;
};

} // namespace slab
