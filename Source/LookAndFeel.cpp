#include "LookAndFeel.h"

namespace cassette404
{

GraffitiLookAndFeel::GraffitiLookAndFeel()
{
    setColour(background, juce::Colour(0xFFE6D8C6)); // Warm cream/beige for outer background
    setColour(text, juce::Colour(0xFF1A1A1A));         // Dark text
    setColour(accent, juce::Colour(0xFFE83F6F));     // Neon/acid pink
    setColour(outline, juce::Colour(0xFF1A1A1A).withAlpha(0.5f));
    setColour(shadow, juce::Colour(0x80000000));      // Soft shadow
    setColour(highlight, juce::Colours::white.withAlpha(0.1f));

    // Also set some standard JUCE colours to our custom ones
    setColour(juce::Slider::rotarySliderFillColourId, findColour(accent));
    setColour(juce::Slider::thumbColourId, findColour(accent));
    setColour(juce::Label::textColourId, findColour(text));
    setColour(juce::ResizableWindow::backgroundColourId, findColour(background));
    setColour(juce::Slider::backgroundColourId, juce::Colour(0xFFE83F6F)); // Bright red panel color to match design
}

void GraffitiLookAndFeel::drawRotarySlider(juce::Graphics& g, int x, int y, int width, int height, float sliderPos, float rotaryStartAngle, float rotaryEndAngle, juce::Slider& slider)
{
    auto bounds = juce::Rectangle<int>(x, y, width, height).toFloat().reduced(5);
    auto radius = juce::jmin(bounds.getWidth(), bounds.getHeight()) / 2.0f;
    auto centre = bounds.getCentre();
    auto angle = rotaryStartAngle + sliderPos * (rotaryEndAngle - rotaryStartAngle);

    // Drop shadow
    g.setColour(juce::Colours::black.withAlpha(0.3f));
    g.fillEllipse(bounds.translated(1, 2).expanded(2));

    // Knob body - darker to match design
    juce::Colour baseColour(0xFF2A2A2A);
    g.setColour(baseColour);
    g.fillEllipse(bounds);

    // Rim
    g.setColour(juce::Colours::black.withAlpha(0.6f));
    g.drawEllipse(bounds, 2.0f);

    // Inner circle
    auto innerBounds = bounds.reduced(radius * 0.15f);
    g.setColour(baseColour.brighter(0.1f));
    g.fillEllipse(innerBounds);

    // Pink indicator - thicker and more visible
    juce::Path p;
    auto pointerLength = radius * 0.7f;
    auto pointerThickness = radius * 0.2f;
    p.addRectangle(-pointerThickness / 2, -radius + 8, pointerThickness, pointerLength);
    p.applyTransform(juce::AffineTransform::rotation(angle).translated(centre));
    g.setColour(findColour(accent));
    g.fillPath(p);

    // Remove tick marks for cleaner look like in design
}

} // namespace cassette404