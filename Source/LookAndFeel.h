#pragma once
#include <JuceHeader.h>

namespace cassette404
{

class GraffitiLookAndFeel : public juce::LookAndFeel_V4
{
public:
    enum ColourIds {
        background = 0x1001200,
        text = 0x1001201,
        accent = 0x1001202,
        outline = 0x1001203,
        shadow = 0x1001204,
        highlight = 0x1001205,
    };

    GraffitiLookAndFeel();
    void drawRotarySlider(juce::Graphics&, int x, int y, int width, int height, float sliderPos,
                          float rotaryStartAngle, float rotaryEndAngle, juce::Slider&) override;
};

} // namespace cassette404