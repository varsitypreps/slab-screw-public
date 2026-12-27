#include "VinylPlatter.h"
#include <cmath>

namespace slab
{

VinylPlatter::VinylPlatter()
{
    setOpaque (false);
}

void VinylPlatter::tick (double deltaSeconds)
{
    if (! dragging_)
        rotation_ += speed_ * static_cast<float> (deltaSeconds) * 3.4f;
    while (rotation_ > juce::MathConstants<float>::twoPi)
        rotation_ -= juce::MathConstants<float>::twoPi;
    while (rotation_ < 0.0f)
        rotation_ += juce::MathConstants<float>::twoPi;
    repaint();
}

float VinylPlatter::angleFromEvent (const juce::MouseEvent& e) const
{
    const auto c = getLocalBounds().toFloat().getCentre();
    return std::atan2 (static_cast<float> (e.y) - c.y, static_cast<float> (e.x) - c.x);
}

void VinylPlatter::mouseDown (const juce::MouseEvent& e)
{
    dragging_ = true;
    lastAngle_ = angleFromEvent (e);
}

void VinylPlatter::mouseDrag (const juce::MouseEvent& e)
{
    const float a = angleFromEvent (e);
    float delta = a - lastAngle_;
    if (delta > juce::MathConstants<float>::pi)
        delta -= juce::MathConstants<float>::twoPi;
    if (delta < -juce::MathConstants<float>::pi)
        delta += juce::MathConstants<float>::twoPi;
    lastAngle_ = a;
    rotation_ += delta;
    if (onScratch)
        onScratch (delta / juce::MathConstants<float>::twoPi * 0.08f);
}

void VinylPlatter::mouseUp (const juce::MouseEvent&)
{
    dragging_ = false;
}

void VinylPlatter::paint (juce::Graphics& g)
{
    auto bounds = getLocalBounds().toFloat().reduced (4.0f);
    const float size = juce::jmin (bounds.getWidth(), bounds.getHeight());
    auto platter = juce::Rectangle<float> (0, 0, size, size).withCentre (bounds.getCentre());
    const auto c = platter.getCentre();
    const float radius = size * 0.5f;

    // Plinth
    g.setColour (theme::recess);
    g.fillEllipse (platter.expanded (6.0f));
    g.setColour (theme::bevelHi.withAlpha (0.5f));
    g.drawEllipse (platter.expanded (6.0f), 1.2f);

    // Vinyl
    g.setColour (theme::vinyl);
    g.fillEllipse (platter);

    for (int i = 0; i < 18; ++i)
    {
        const float rr = radius * (0.38f + 0.58f * (static_cast<float> (i) / 18.0f));
        g.setColour (theme::groove.withAlpha (0.55f + 0.02f * static_cast<float> (i % 3)));
        g.drawEllipse (c.x - rr, c.y - rr, rr * 2.0f, rr * 2.0f, 0.7f);
    }

    // Strobe rim
    const int dots = 48;
    for (int i = 0; i < dots; ++i)
    {
        const float a = rotation_ * 2.0f + juce::MathConstants<float>::twoPi * static_cast<float> (i) / static_cast<float> (dots);
        const float rr = radius * 0.955f;
        const float dx = c.x + std::cos (a) * rr;
        const float dy = c.y + std::sin (a) * rr;
        g.setColour ((i % 2 == 0) ? theme::syrupGlow : theme::cupWarm.withAlpha (0.55f));
        g.fillEllipse (dx - 1.6f, dy - 1.6f, 3.2f, 3.2f);
    }

    // Label
    const float labelR = radius * 0.32f;
    g.setColour (theme::syrup);
    g.fillEllipse (c.x - labelR, c.y - labelR, labelR * 2.0f, labelR * 2.0f);
    g.setColour (theme::syrupHot);
    g.drawEllipse (c.x - labelR, c.y - labelR, labelR * 2.0f, labelR * 2.0f, 1.4f);
    theme::drawDoubleCup (g, juce::Rectangle<float> (c.x - labelR * 0.55f, c.y - labelR * 0.62f,
                                                     labelR * 1.1f, labelR * 1.05f),
                          theme::cup, theme::chassis);
    g.setColour (theme::chassis);
    g.setFont (juce::Font (juce::FontOptions (11.0f).withStyle ("Bold")));
    g.drawText ("DECK " + deckLabel_, juce::Rectangle<float> (c.x - labelR, c.y + labelR * 0.28f, labelR * 2.0f, 14.0f),
                juce::Justification::centred);

    // Spindle
    g.setColour (theme::cup);
    g.fillEllipse (c.x - 3.5f, c.y - 3.5f, 7.0f, 7.0f);

    // Position marker
    const float markerA = rotation_ + playhead_ * juce::MathConstants<float>::twoPi;
    juce::Path marker;
    marker.addRoundedRectangle (-1.4f, -radius * 0.90f, 2.8f, radius * 0.52f, 1.0f);
    g.setColour (theme::cup);
    g.fillPath (marker, juce::AffineTransform::rotation (markerA).translated (c.x, c.y));

    // Tonearm
    const float armBaseX = platter.getRight() - 8.0f;
    const float armBaseY = platter.getY() + 10.0f;
    const float armAngle = -0.55f + playhead_ * 0.35f;
    juce::Path arm;
    arm.startNewSubPath (0.0f, 0.0f);
    arm.lineTo (0.0f, radius * 0.78f);
    g.setColour (theme::cupWarm);
    g.strokePath (arm, juce::PathStrokeType (3.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded),
                  juce::AffineTransform::rotation (armAngle).translated (armBaseX, armBaseY));
    g.setColour (theme::syrup);
    g.fillEllipse (armBaseX - 7.0f, armBaseY - 7.0f, 14.0f, 14.0f);
    g.setColour (theme::chassis);
    g.fillEllipse (armBaseX - 3.0f, armBaseY - 3.0f, 6.0f, 6.0f);
}

} // namespace slab
