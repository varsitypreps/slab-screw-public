#pragma once

#include "Theme.h"
#include <juce_gui_basics/juce_gui_basics.h>
#include <functional>

namespace slab
{

class VinylPlatter : public juce::Component
{
public:
    VinylPlatter();

    void setSpeed (float speed) noexcept { speed_ = speed; }
    void setPlayhead (float pos01) noexcept { playhead_ = pos01; }
    void setDeckLabel (const juce::String& label) { deckLabel_ = label; }

    std::function<void (float deltaNormalized)> onScratch;

    void paint (juce::Graphics& g) override;
    void mouseDown (const juce::MouseEvent& e) override;
    void mouseDrag (const juce::MouseEvent& e) override;
    void mouseUp (const juce::MouseEvent& e) override;
    void tick (double deltaSeconds);

private:
    float angleFromEvent (const juce::MouseEvent& e) const;

    float rotation_ = 0.0f;
    float speed_ = 1.0f;
    float playhead_ = 0.0f;
    float lastAngle_ = 0.0f;
    bool dragging_ = false;
    juce::String deckLabel_ { "A" };
};

} // namespace slab
