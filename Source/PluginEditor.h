#pragma once

#include <juce_events/juce_events.h>
#include "PluginProcessor.h"
#include "Utilities.h"
#include "LookAndFeel.h"
#include "VUMeter.h"

namespace cassette404
{

class Cassette404AudioProcessorEditor : public juce::AudioProcessorEditor, public juce::Timer
{
public:
    using SliderAtt = juce::AudioProcessorValueTreeState::SliderAttachment;
    using ButtonAtt = juce::AudioProcessorValueTreeState::ButtonAttachment;

    Cassette404AudioProcessorEditor(Cassette404AudioProcessor&);
    ~Cassette404AudioProcessorEditor() override;

    void paint(juce::Graphics&) override;
    void resized() override;
    void timerCallback() override;

private:
    Cassette404AudioProcessor& audioProcessor;

    GraffitiLookAndFeel graffitiLnF;

    juce::Slider drive, headBump, wowDepth, wowRate, flutterDepth, flutterRate, mix, hiss, scatterMix;
    juce::Label lDrive, lHeadBump, lWowDepth, lWowRate, lFlutterDepth, lFlutterRate, lMix, lHiss, lScatterMix;
    std::unique_ptr<SliderAtt> aDrive, aHeadBump, aWowDepth, aWowRate, aFlutterDepth, aFlutterRate, aMix, aHiss, aScatterMix;

    juce::TextButton scatterOnOff;
    juce::Label lScatterOnOff;
    std::unique_ptr<ButtonAtt> aScatterOnOff;

    juce::ComboBox scatterSize;
    juce::Label lScatterSize;

    // Removed VU meters to match new design layout
    // VUMeter vuMeterL, vuMeterR;

    // Spool animation angles for cassette window
    float spoolAngleL = 0.0f, spoolAngleR = 0.0f;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(Cassette404AudioProcessorEditor)
};

} // namespace cassette404