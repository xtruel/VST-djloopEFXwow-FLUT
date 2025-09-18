#pragma once
#include <JuceHeader.h>

namespace cassette404 {

struct Preset {
    juce::String name;
    juce::NamedValueSet values; // id -> var
};

class Presets
{
public:
    Presets();

    const juce::Array<Preset>& getFactory() const { return factory; }

    void applyPreset(juce::AudioProcessorValueTreeState& apvts, int index) const;
    int getIndex() const { return currentIndex; }
    void setIndex(int idx) { currentIndex = juce::jlimit(0, factory.size()-1, idx); }
    void next();
    void prev();

    juce::String saveUserPresetToXml(juce::AudioProcessorValueTreeState& apvts) const;

private:
    juce::Array<Preset> factory;
    int currentIndex = 0;
};

} // namespace cassette404