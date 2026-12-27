#pragma once

#include "Theme.h"
#include <juce_gui_basics/juce_gui_basics.h>
#include <functional>
#include <vector>

namespace slab
{

class XYPad : public juce::Component
{
public:
    XYPad();

    void setPosition (float x, float y);
    float x() const noexcept { return x_; }
    float y() const noexcept { return y_; }

    std::function<void (float x, float y, bool dragging)> onChange;

    void paint (juce::Graphics& g) override;
    void mouseDown (const juce::MouseEvent& e) override;
    void mouseDrag (const juce::MouseEvent& e) override;
    void mouseUp (const juce::MouseEvent& e) override;

private:
    void updateFromEvent (const juce::MouseEvent& e, bool dragging);

    float x_ = 0.5f;
    float y_ = 0.5f;
    std::vector<juce::Point<float>> trail_;
};

} // namespace slab
