#pragma once

#include "Theme.h"
#include <juce_gui_basics/juce_gui_basics.h>
#include <functional>
#include <vector>

namespace slab
{

class WaveformView : public juce::Component
{
public:
    WaveformView();

    void setWaveform (const float* data, int n, bool bipolar);
    void setPlayhead (float pos01) noexcept { playhead_ = pos01; }
    void setLiveMode (bool live) noexcept { live_ = live; }

    std::function<void (float pos01)> onSeek;

    void paint (juce::Graphics& g) override;
    void mouseDown (const juce::MouseEvent& e) override;
    void mouseDrag (const juce::MouseEvent& e) override;

private:
    void seekFromEvent (const juce::MouseEvent& e);

    std::vector<float> peaks_;
    float playhead_ = 0.0f;
    bool bipolar_ = false;
    bool live_ = true;
};

} // namespace slab
