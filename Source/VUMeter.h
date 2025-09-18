#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

namespace cassette404
{

class VUMeter : public juce::Component, public juce::Timer
{
public:
    VUMeter();

    void paint(juce::Graphics& g) override;
    void resized() override;
    void timerCallback() override;

    void setLevel(float newLevel);

private:
    float level = 0.0f;
    float peakLevel = 0.0f;
    int peakHoldCount = 0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(VUMeter)
};

} // namespace cassette404