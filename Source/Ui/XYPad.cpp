#include "XYPad.h"

namespace slab
{

XYPad::XYPad()
{
    setOpaque (false);
}

void XYPad::setPosition (float x, float y)
{
    x_ = juce::jlimit (0.0f, 1.0f, x);
    y_ = juce::jlimit (0.0f, 1.0f, y);
    repaint();
}

void XYPad::updateFromEvent (const juce::MouseEvent& e, bool dragging)
{
    auto r = getLocalBounds().toFloat().reduced (6.0f);
    x_ = juce::jlimit (0.0f, 1.0f, (static_cast<float> (e.x) - r.getX()) / r.getWidth());
    y_ = juce::jlimit (0.0f, 1.0f, 1.0f - (static_cast<float> (e.y) - r.getY()) / r.getHeight());
    trail_.push_back ({ x_, y_ });
    if (trail_.size() > 28)
        trail_.erase (trail_.begin());
    if (onChange)
        onChange (x_, y_, dragging);
    repaint();
}

void XYPad::mouseDown (const juce::MouseEvent& e) { updateFromEvent (e, true); }
void XYPad::mouseDrag (const juce::MouseEvent& e) { updateFromEvent (e, true); }
void XYPad::mouseUp (const juce::MouseEvent& e)
{
    updateFromEvent (e, false);
}

void XYPad::paint (juce::Graphics& g)
{
    auto r = getLocalBounds().toFloat();
    theme::drawRecess (g, r, 6.0f);
    auto inner = r.reduced (8.0f);

    g.setColour (theme::bevelHi.withAlpha (0.25f));
    for (int i = 1; i < 4; ++i)
    {
        const float x = inner.getX() + inner.getWidth() * static_cast<float> (i) / 4.0f;
        const float y = inner.getY() + inner.getHeight() * static_cast<float> (i) / 4.0f;
        g.drawVerticalLine (static_cast<int> (x), inner.getY(), inner.getBottom());
        g.drawHorizontalLine (static_cast<int> (y), inner.getX(), inner.getRight());
    }

    for (size_t i = 0; i < trail_.size(); ++i)
    {
        const float a = static_cast<float> (i + 1) / static_cast<float> (trail_.size());
        const auto p = trail_[i];
        const float px = inner.getX() + p.x * inner.getWidth();
        const float py = inner.getBottom() - p.y * inner.getHeight();
        g.setColour (theme::syrupGlow.withAlpha (0.12f + 0.45f * a));
        g.fillEllipse (px - 3.0f, py - 3.0f, 6.0f, 6.0f);
    }

    const float cx = inner.getX() + x_ * inner.getWidth();
    const float cy = inner.getBottom() - y_ * inner.getHeight();
    g.setColour (theme::syrup.withAlpha (0.85f));
    g.drawLine (inner.getX(), cy, inner.getRight(), cy, 1.0f);
    g.drawLine (cx, inner.getY(), cx, inner.getBottom(), 1.0f);
    g.setColour (theme::syrupGlow);
    g.fillEllipse (cx - 7.0f, cy - 7.0f, 14.0f, 14.0f);
    g.setColour (theme::cup);
    g.drawEllipse (cx - 7.0f, cy - 7.0f, 14.0f, 14.0f, 1.2f);
}

} // namespace slab
