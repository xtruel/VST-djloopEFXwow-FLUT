#include "VUMeter.h"

namespace cassette404
{

VUMeter::VUMeter()
{
    startTimerHz(30);
}

void VUMeter::paint(juce::Graphics& g)
{
    auto bounds = getLocalBounds().toFloat();
    g.setColour(juce::Colours::black);
    g.fillRoundedRectangle(bounds, 5.0f);

    g.setColour(juce::Colours::green);
    const auto scaledY = juce::jmap(level, 0.0f, 1.0f, bounds.getHeight(), 0.0f);
    g.fillRoundedRectangle(bounds.withY(scaledY).withHeight(bounds.getHeight() - scaledY), 5.0f);
}

void VUMeter::resized()
{
}

void VUMeter::timerCallback()
{
    // For now, just a placeholder to show some movement
    level = level * 0.7f;
    repaint();
}

void VUMeter::setLevel(float newLevel)
{
    level = newLevel;
}

} // namespace cassette404