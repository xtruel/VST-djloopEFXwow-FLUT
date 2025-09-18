#include "Presets.h"

namespace cassette404 {

static constexpr const char* PID_Drive = "Drive_dB";
static constexpr const char* PID_WowDepth = "WowDepth_ms";
static constexpr const char* PID_WowRate = "WowRate_Hz";
static constexpr const char* PID_FlutterDepth = "FlutterDepth_ms";
static constexpr const char* PID_FlutterRate = "FlutterRate_Hz";
static constexpr const char* PID_HeadBump = "HeadBump_dB";
static constexpr const char* PID_Mix = "Mix_%";
static constexpr const char* PID_Hiss = "Hiss_dB";
static constexpr const char* PID_ScatterMode = "ScatterMode";
static constexpr const char* PID_ScatterSize = "ScatterSize";
static constexpr const char* PID_ScatterMix = "ScatterMix_%";

Presets::Presets()
{
    auto add = [this](const juce::String& name, std::initializer_list<std::pair<juce::String, juce::var>> list){
        Preset p; p.name = name; for (auto& kv : list) p.values.set(kv.first, kv.second); factory.add(p);
    };

    add("Init", {
        { PID_Drive, 6.0 }, { PID_HeadBump, 3.0 }, { PID_WowDepth, 5.0 }, { PID_WowRate, 0.4 },
        { PID_FlutterDepth, 0.6 }, { PID_FlutterRate, 8.0 }, { PID_Mix, 60.0 }, { PID_Hiss, -48.0 },
        { PID_ScatterMode, 0 }, { PID_ScatterSize, 1 }, { PID_ScatterMix, 50.0 }
    });

    add("Walkman 1992", {
        { PID_Drive, 8.0 }, { PID_HeadBump, 2.0 }, { PID_WowDepth, 3.0 }, { PID_WowRate, 0.5 },
        { PID_FlutterDepth, 0.5 }, { PID_FlutterRate, 7.0 }, { PID_Mix, 55.0 }, { PID_Hiss, -44.0 },
        { PID_ScatterMode, 0 }, { PID_ScatterSize, 1 }, { PID_ScatterMix, 50.0 }
    });

    add("Home Dub", {
        { PID_Drive, 14.0 }, { PID_HeadBump, 3.0 }, { PID_WowDepth, 7.0 }, { PID_WowRate, 0.3 },
        { PID_FlutterDepth, 1.2 }, { PID_FlutterRate, 9.0 }, { PID_Mix, 65.0 }, { PID_Hiss, -42.0 },
        { PID_ScatterMode, 1 }, { PID_ScatterSize, 1 }, { PID_ScatterMix, 40.0 }
    });

    add("Studio Cassette", {
        { PID_Drive, 5.0 }, { PID_HeadBump, 1.5 }, { PID_WowDepth, 2.0 }, { PID_WowRate, 0.2 },
        { PID_FlutterDepth, 0.3 }, { PID_FlutterRate, 6.0 }, { PID_Mix, 50.0 }, { PID_Hiss, -54.0 },
        { PID_ScatterMode, 0 }, { PID_ScatterSize, 1 }, { PID_ScatterMix, 50.0 }
    });

    add("Tape Stop FX", {
        { PID_Drive, 6.0 }, { PID_HeadBump, 3.0 }, { PID_WowDepth, 1.0 }, { PID_WowRate, 0.4 },
        { PID_FlutterDepth, 0.2 }, { PID_FlutterRate, 8.0 }, { PID_Mix, 60.0 }, { PID_Hiss, -60.0 },
        { PID_ScatterMode, 3 }, { PID_ScatterSize, 2 }, { PID_ScatterMix, 60.0 }
    });

    add("Reverse Chop", {
        { PID_Drive, 10.0 }, { PID_HeadBump, 3.0 }, { PID_WowDepth, 4.0 }, { PID_WowRate, 0.6 },
        { PID_FlutterDepth, 0.7 }, { PID_FlutterRate, 9.0 }, { PID_Mix, 70.0 }, { PID_Hiss, -50.0 },
        { PID_ScatterMode, 2 }, { PID_ScatterSize, 1 }, { PID_ScatterMix, 55.0 }
    });
}

void Presets::applyPreset(juce::AudioProcessorValueTreeState& apvts, int index) const
{
    if (index < 0 || index >= factory.size()) return;
    auto& p = factory.getReference(index);
    for (auto& k : p.values)
        if (auto* param = apvts.getParameter(k.name.toString()))
            param->setValueNotifyingHost(param->getNormalisableRange().convertTo0to1((float) (double) k.value));
}

void Presets::next()
{
    if (factory.isEmpty()) return;
    currentIndex = (currentIndex + 1) % factory.size();
}

void Presets::prev()
{
    if (factory.isEmpty()) return;
    currentIndex = (currentIndex - 1 + factory.size()) % factory.size();
}

juce::String Presets::saveUserPresetToXml(juce::AudioProcessorValueTreeState& apvts) const
{
    if (auto xml = apvts.copyState().createXml())
        return xml->toString();
    return {};
}

} // namespace cassette404