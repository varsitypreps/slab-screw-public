#include "WaveformView.h"
#include <cmath>

namespace slab
{

WaveformView::WaveformView()
{
    peaks_.assign (256, 0.0f);
}

void WaveformView::setWaveform (const float* data, int n, bool bipolar)
{
    bipolar_ = bipolar;
    peaks_.assign (static_cast<size_t> (std::max (n, 1)), 0.0f);
    if (data != nullptr)
        std::copy (data, data + n, peaks_.begin());
    repaint();
}

void WaveformView::seekFromEvent (const juce::MouseEvent& e)
{
    if (live_ || ! onSeek)
        return;
    const float x = juce::jlimit (0.0f, 1.0f, static_cast<float> (e.x) / static_cast<float> (std::max (1, getWidth())));
    onSeek (x);
}

void WaveformView::mouseDown (const juce::MouseEvent& e) { seekFromEvent (e); }
void WaveformView::mouseDrag (const juce::MouseEvent& e) { seekFromEvent (e); }

void WaveformView::paint (juce::Graphics& g)
{
    auto r = getLocalBounds().toFloat();
    theme::drawRecess (g, r, 5.0f);
    r = r.reduced (4.0f);

    const int n = static_cast<int> (peaks_.size());
    if (n <= 1)
        return;

    juce::Path path;
    const float mid = r.getCentreY();
    const float amp = r.getHeight() * 0.46f;

    if (bipolar_)
    {
        path.startNewSubPath (r.getX(), mid);
        for (int i = 0; i < n; ++i)
        {
            const float x = r.getX() + r.getWidth() * static_cast<float> (i) / static_cast<float> (n - 1);
            const float y = mid - juce::jlimit (-1.0f, 1.0f, peaks_[static_cast<size_t> (i)] * 1.8f) * amp;
            path.lineTo (x, y);
        }
        g.setColour (theme::syrup.withAlpha (0.9f));
        g.strokePath (path, juce::PathStrokeType (1.3f));
    }
    else
    {
        for (int i = 0; i < n; ++i)
        {
            const float x = r.getX() + r.getWidth() * static_cast<float> (i) / static_cast<float> (n);
            const float w = std::max (1.0f, r.getWidth() / static_cast<float> (n) - 0.4f);
            const float h = juce::jlimit (1.0f, amp, std::fabs (peaks_[static_cast<size_t> (i)]) * amp * 1.6f);
            g.setColour (theme::syrup.withAlpha (0.85f));
            g.fillRect (x, mid - h, w, h * 2.0f);
        }
    }

    const float px = r.getX() + playhead_ * r.getWidth();
    g.setColour (theme::cup);
    g.drawLine (px, r.getY(), px, r.getBottom(), 1.4f);
    g.setColour (theme::syrupGlow.withAlpha (0.35f));
    g.fillRect (px - 3.0f, r.getY(), 6.0f, r.getHeight());
}

} // namespace slab
