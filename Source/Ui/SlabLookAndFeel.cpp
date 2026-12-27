#include "SlabLookAndFeel.h"
#include "BinaryData.h"

namespace slab
{

SlabLookAndFeel::SlabLookAndFeel()
{
    regular_  = juce::Typeface::createSystemTypefaceFor (BinaryData::InterRegular_ttf, BinaryData::InterRegular_ttfSize);
    medium_   = juce::Typeface::createSystemTypefaceFor (BinaryData::InterMedium_ttf, BinaryData::InterMedium_ttfSize);
    semibold_ = juce::Typeface::createSystemTypefaceFor (BinaryData::InterSemiBold_ttf, BinaryData::InterSemiBold_ttfSize);

    setColour (juce::ResizableWindow::backgroundColourId, theme::chassis);
    setColour (juce::Label::textColourId, theme::text);
    setColour (juce::Slider::textBoxTextColourId, theme::text);
    setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
    setColour (juce::ComboBox::backgroundColourId, theme::recess);
    setColour (juce::ComboBox::textColourId, theme::text);
    setColour (juce::ComboBox::outlineColourId, theme::bevelHi);
    setColour (juce::PopupMenu::backgroundColourId, theme::panel);
    setColour (juce::PopupMenu::textColourId, theme::text);
    setColour (juce::PopupMenu::highlightedBackgroundColourId, theme::syrup.withAlpha (0.25f));
    setColour (juce::TextButton::textColourOffId, theme::text);
    setColour (juce::TextButton::textColourOnId, theme::chassis);
}

juce::Font SlabLookAndFeel::font (float height, bool semi) const
{
    auto face = semi ? semibold_ : regular_;
    if (face == nullptr)
        return juce::Font (juce::FontOptions (height));
    return juce::Font (juce::FontOptions (face).withHeight (height));
}

juce::Font SlabLookAndFeel::getLabelFont (juce::Label&) { return font (12.0f); }
juce::Font SlabLookAndFeel::getComboBoxFont (juce::ComboBox&) { return font (12.0f); }
juce::Font SlabLookAndFeel::getTextButtonFont (juce::TextButton&, int) { return font (11.5f, true); }
juce::Font SlabLookAndFeel::getPopupMenuFont() { return font (13.0f); }

void SlabLookAndFeel::drawRotarySlider (juce::Graphics& g, int x, int y, int w, int h,
                                        float sliderPos, float startAngle, float endAngle, juce::Slider& s)
{
    auto bounds = juce::Rectangle<float> (static_cast<float> (x), static_cast<float> (y),
                                          static_cast<float> (w), static_cast<float> (h)).reduced (4.0f);
    const float radius = juce::jmin (bounds.getWidth(), bounds.getHeight()) * 0.5f;
    const auto c = bounds.getCentre();
    const float angle = startAngle + sliderPos * (endAngle - startAngle);

    g.setColour (theme::recess);
    g.fillEllipse (c.x - radius, c.y - radius, radius * 2.0f, radius * 2.0f);
    g.setColour (theme::bevelHi);
    g.drawEllipse (c.x - radius, c.y - radius, radius * 2.0f, radius * 2.0f, 1.2f);

    juce::Path arc;
    arc.addCentredArc (c.x, c.y, radius - 3.0f, radius - 3.0f, 0.0f, startAngle, angle, true);
    g.setColour (s.isEnabled() ? theme::syrup : theme::muted);
    g.strokePath (arc, juce::PathStrokeType (2.4f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    juce::Path pointer;
    const float pr = radius * 0.62f;
    pointer.addRoundedRectangle (-1.3f, -pr, 2.6f, pr * 0.55f, 1.0f);
    g.setColour (theme::cup);
    g.fillPath (pointer, juce::AffineTransform::rotation (angle).translated (c.x, c.y));

    g.setColour (theme::syrupGlow.withAlpha (0.18f));
    g.fillEllipse (c.x - radius * 0.22f, c.y - radius * 0.22f, radius * 0.44f, radius * 0.44f);
}

void SlabLookAndFeel::drawLinearSlider (juce::Graphics& g, int x, int y, int w, int h,
                                        float sliderPos, float, float,
                                        juce::Slider::SliderStyle style, juce::Slider& s)
{
    const bool vertical = style == juce::Slider::LinearVertical || style == juce::Slider::LinearBarVertical;
    auto bounds = juce::Rectangle<float> (static_cast<float> (x), static_cast<float> (y),
                                          static_cast<float> (w), static_cast<float> (h));

    if (vertical)
    {
        const float trackW = 6.0f;
        auto track = juce::Rectangle<float> (bounds.getCentreX() - trackW * 0.5f, bounds.getY() + 6.0f,
                                             trackW, bounds.getHeight() - 12.0f);
        g.setColour (theme::recess);
        g.fillRoundedRectangle (track, 3.0f);
        g.setColour (theme::syrup.withAlpha (0.85f));
        g.fillRoundedRectangle (track.withTop (sliderPos), 3.0f);

        auto cap = juce::Rectangle<float> (bounds.getCentreX() - 11.0f, sliderPos - 7.0f, 22.0f, 14.0f);
        g.setColour (theme::syrupHot);
        g.fillRoundedRectangle (cap, 3.0f);
        g.setColour (theme::cup.withAlpha (0.85f));
        g.drawRoundedRectangle (cap.reduced (0.6f), 3.0f, 1.0f);
        g.setColour (theme::chassis);
        g.fillRect (cap.getCentreX() - 6.0f, cap.getCentreY() - 0.6f, 12.0f, 1.2f);
    }
    else
    {
        const float trackH = 6.0f;
        auto track = juce::Rectangle<float> (bounds.getX() + 6.0f, bounds.getCentreY() - trackH * 0.5f,
                                             bounds.getWidth() - 12.0f, trackH);
        g.setColour (theme::recess);
        g.fillRoundedRectangle (track, 3.0f);
        g.setColour (theme::syrup.withAlpha (0.8f));
        g.fillRoundedRectangle (track.withRight (sliderPos), 3.0f);

        auto cap = juce::Rectangle<float> (sliderPos - 7.0f, bounds.getCentreY() - 12.0f, 14.0f, 24.0f);
        g.setColour (theme::syrupHot);
        g.fillRoundedRectangle (cap, 3.0f);
        g.setColour (theme::cup);
        g.drawRoundedRectangle (cap.reduced (0.6f), 3.0f, 1.0f);
    }

    juce::ignoreUnused (s);
}

void SlabLookAndFeel::drawButtonBackground (juce::Graphics& g, juce::Button& b, const juce::Colour&,
                                            bool highlighted, bool down)
{
    auto r = b.getLocalBounds().toFloat().reduced (0.8f);
    const bool on = b.getToggleState() || down;
    g.setColour (on ? theme::syrup : (highlighted ? theme::chassisHi.brighter (0.08f) : theme::chassisHi));
    g.fillRoundedRectangle (r, 4.0f);
    g.setColour (on ? theme::syrupGlow : theme::bevelHi);
    g.drawRoundedRectangle (r, 4.0f, 1.0f);
}

void SlabLookAndFeel::drawButtonText (juce::Graphics& g, juce::TextButton& b, bool, bool)
{
    g.setFont (font (11.0f, true));
    g.setColour (b.getToggleState() ? theme::chassis : theme::text);
    g.drawFittedText (b.getButtonText(), b.getLocalBounds().reduced (2), juce::Justification::centred, 1);
}

void SlabLookAndFeel::drawComboBox (juce::Graphics& g, int width, int height, bool,
                                    int, int, int, int, juce::ComboBox&)
{
    auto r = juce::Rectangle<float> (0, 0, static_cast<float> (width), static_cast<float> (height));
    theme::drawRecess (g, r, 4.0f);
    juce::Path arrow;
    const float cx = r.getRight() - 12.0f;
    const float cy = r.getCentreY();
    arrow.addTriangle (cx - 4.0f, cy - 2.0f, cx + 4.0f, cy - 2.0f, cx, cy + 3.5f);
    g.setColour (theme::syrup);
    g.fillPath (arrow);
}

void SlabLookAndFeel::drawPopupMenuBackground (juce::Graphics& g, int w, int h)
{
    g.fillAll (theme::panel);
    g.setColour (theme::syrup.withAlpha (0.4f));
    g.drawRect (0, 0, w, h, 1);
}

void SlabLookAndFeel::drawToggleButton (juce::Graphics& g, juce::ToggleButton& b, bool highlighted, bool down)
{
    drawButtonBackground (g, b, {}, highlighted, down);
    g.setFont (font (11.0f, true));
    g.setColour (b.getToggleState() ? theme::chassis : theme::text);
    g.drawFittedText (b.getButtonText(), b.getLocalBounds().reduced (2), juce::Justification::centred, 1);
}

} // namespace slab
