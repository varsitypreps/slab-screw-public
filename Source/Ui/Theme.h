#pragma once

#include <juce_graphics/juce_graphics.h>

namespace slab
{
namespace theme
{
    inline const juce::Colour chassis     { 0xff111215 };
    inline const juce::Colour chassisHi   { 0xff191B20 };
    inline const juce::Colour panel       { 0xff16181D };
    inline const juce::Colour recess      { 0xff0C0D10 };
    inline const juce::Colour bevelHi     { 0xff2A2D34 };
    inline const juce::Colour bevelLo     { 0xff08090B };
    inline const juce::Colour syrup       { 0xffF5C518 };
    inline const juce::Colour syrupHot    { 0xffFFB800 };
    inline const juce::Colour syrupGlow   { 0xffFFD84D };
    inline const juce::Colour cup         { 0xffF4F2EC };
    inline const juce::Colour cupWarm     { 0xffE5E1D6 };
    inline const juce::Colour text        { 0xffF4F2EC };
    inline const juce::Colour muted       { 0xff9A968C };
    inline const juce::Colour meterGreen  { 0xff7CDB6A };
    inline const juce::Colour meterRed    { 0xffE24B4B };
    inline const juce::Colour vinyl       { 0xff0A0A0C };
    inline const juce::Colour groove      { 0xff1C1D22 };

    inline constexpr int kBaseWidth  = 1400;
    inline constexpr int kBaseHeight = 920;

    inline void fillChassis (juce::Graphics& g, juce::Rectangle<float> r)
    {
        juce::ColourGradient grad (chassisHi, r.getX(), r.getY(),
                                   chassis, r.getX(), r.getBottom(), false);
        g.setGradientFill (grad);
        g.fillRect (r);
    }

    inline void drawPanel (juce::Graphics& g, juce::Rectangle<float> r, float radius = 8.0f)
    {
        g.setColour (bevelLo);
        g.fillRoundedRectangle (r.translated (0.0f, 1.2f), radius);
        g.setColour (panel);
        g.fillRoundedRectangle (r, radius);
        g.setColour (bevelHi.withAlpha (0.55f));
        g.drawRoundedRectangle (r.reduced (0.6f), radius, 1.0f);
        g.setColour (juce::Colours::black.withAlpha (0.35f));
        g.drawRoundedRectangle (r, radius, 1.0f);
    }

    inline void drawRecess (juce::Graphics& g, juce::Rectangle<float> r, float radius = 6.0f)
    {
        g.setColour (recess);
        g.fillRoundedRectangle (r, radius);
        g.setColour (juce::Colours::black.withAlpha (0.55f));
        g.drawRoundedRectangle (r, radius, 1.1f);
        g.setColour (bevelHi.withAlpha (0.25f));
        g.drawRoundedRectangle (r.reduced (1.2f), radius - 0.5f, 0.8f);
    }

    inline void drawDoubleCup (juce::Graphics& g, juce::Rectangle<float> bounds, juce::Colour cupColour, juce::Colour dripColour)
    {
        auto r = bounds.reduced (1.0f);
        const float w = r.getWidth();
        const float h = r.getHeight();

        auto makeCup = [&] (float x, float y, float cw, float ch) -> juce::Path
        {
            juce::Path p;
            p.startNewSubPath (x + cw * 0.10f, y + ch * 0.16f);
            p.lineTo (x + cw * 0.90f, y + ch * 0.16f);
            p.lineTo (x + cw * 0.78f, y + ch);
            p.lineTo (x + cw * 0.22f, y + ch);
            p.closeSubPath();
            p.addRoundedRectangle (x, y, cw, ch * 0.22f, ch * 0.08f);
            return p;
        };

        const auto back = makeCup (r.getX() + w * 0.28f, r.getY() + h * 0.06f, w * 0.62f, h * 0.70f);
        const auto front = makeCup (r.getX() + w * 0.06f, r.getY() + h * 0.22f, w * 0.70f, h * 0.72f);

        g.setColour (cupWarm.withAlpha (0.95f));
        g.fillPath (back);
        g.setColour (cupColour);
        g.fillPath (front);
        g.setColour (cupColour.brighter (0.15f));
        g.strokePath (front, juce::PathStrokeType (1.2f));

        juce::Path drip;
        const float dx = r.getX() + w * 0.78f;
        const float dy = r.getY() + h * 0.18f;
        drip.startNewSubPath (dx, dy);
        drip.quadraticTo (dx + w * 0.10f, dy + h * 0.22f, dx + w * 0.03f, dy + h * 0.46f);
        drip.quadraticTo (dx - w * 0.04f, dy + h * 0.24f, dx, dy);
        g.setColour (dripColour);
        g.fillPath (drip);
        g.fillEllipse (dx - w * 0.02f, dy + h * 0.44f, w * 0.12f, h * 0.14f);
    }
}
} // namespace slab
