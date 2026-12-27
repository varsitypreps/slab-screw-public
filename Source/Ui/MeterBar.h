#pragma once

#include "Theme.h"
#include <juce_gui_basics/juce_gui_basics.h>

namespace slab
{

class MeterBar : public juce::Component
{
public:
    void setLevel (float level) noexcept
    {
        level_ = juce::jlimit (0.0f, 1.2f, level);
        repaint();
    }

    void paint (juce::Graphics& g) override
    {
        auto r = getLocalBounds().toFloat();
        theme::drawRecess (g, r, 2.0f);
        const float h = r.getHeight() * juce::jlimit (0.0f, 1.0f, level_);
        auto fill = r.withTop (r.getBottom() - h).reduced (1.5f, 0.0f);
        juce::ColourGradient grad (theme::syrupGlow, fill.getX(), fill.getBottom(),
                                   theme::syrupHot, fill.getX(), fill.getY(), false);
        if (level_ > 0.95f)
            grad = juce::ColourGradient (theme::syrup, fill.getX(), fill.getBottom(),
                                         theme::meterRed, fill.getX(), fill.getY(), false);
        g.setGradientFill (grad);
        g.fillRoundedRectangle (fill, 1.5f);
    }

private:
    float level_ = 0.0f;
};

} // namespace slab
