#pragma once

// Cassette404 - PluginProcessor.h
// Build: see top-level CMakeLists.txt comments.

#include <JuceHeader.h>
#include <juce_dsp/juce_dsp.h>

namespace cassette404 {

class Utilities;
class Presets;

class Cassette404AudioProcessor : public juce::AudioProcessor
{
public:
    Cassette404AudioProcessor();
    ~Cassette404AudioProcessor() override;

    //==============================================================================
    void prepareToPlay(double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;

   #ifndef JucePlugin_PreferredChannelConfigurations
    bool isBusesLayoutSupported(const BusesLayout& layouts) const override;
   #endif

    void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    //==============================================================================
    const juce::String getName() const override { return "Cassette404"; }

    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }

    //==============================================================================
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram(int) override {}
    const juce::String getProgramName(int) override { return {}; }
    void changeProgramName(int, const juce::String&) override {}

    //==============================================================================
    void getStateInformation(juce::MemoryBlock& destData) override;
    void setStateInformation(const void* data, int sizeInBytes) override;

    // Accessors
    juce::AudioProcessorValueTreeState& getAPVTS() { return apvts; }
    float getRMSValue(const int channel) const;

    // UI: meters feed
    float getWowMeter() const { return wowMeter.load(); }
    float getFlutterMeter() const { return flutterMeter.load(); }

    // Scope buffer push
    void pushScope(const float* mono, int num) noexcept;

    // Scatter control (keyboard shortcuts)
    void toggleScatterBypass();
    void nextPreset();
    void prevPreset();

private:
    //==============================================================================
    juce::AudioProcessorValueTreeState apvts { *this, nullptr, "PARAMS", createParameterLayout() };
    static juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();

    // Lightweight RMS meter compatible with older JUCE versions
    struct RmsMeter {
        void reset(float sampleRate, float timeSeconds = 0.5f) {
            fs = sampleRate; tc = timeSeconds; setCoeffs(); z = 0.0f;
        }
        void reset() { z = 0.0f; }
        void setTimeConstant(float timeSeconds) { tc = timeSeconds; setCoeffs(); }
        void setSampleRate(float sampleRate) { fs = sampleRate; setCoeffs(); }
        void processSample(float x) { float s = x * x; z = alpha * z + (1.0f - alpha) * s; }
        float getCurrentRMS() const { return std::sqrt(juce::jmax(0.0f, z)); }
    private:
        void setCoeffs() {
            float tauSamples = juce::jmax(1.0f, tc * fs);
            alpha = std::exp(-1.0f / tauSamples);
        }
        float fs { 48000.0f };
        float tc { 0.5f }; // seconds
        float alpha { 0.999f };
        float z { 0.0f };
    };

    RmsMeter rmsLevelL, rmsLevelR;

    // Smoothing
    struct Smooth {
        juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> v;
    };

    // Parameters cached
    Smooth driveDB, wowDepthMs, wowRateHz, flutterDepthMs, flutterRateHz, headBumpDB, mixPct, hissDB, scatterMixPct;

    std::atomic<float> wowMeter { 0.0f }, flutterMeter { 0.0f };

    // DSP components
    // Pre-emphasis tilt
    juce::dsp::IIR::Filter<float> preEmphasisL, preEmphasisR;

    // Wow/Flutter delay buffers
    struct DelayLine {
        void prepare(int maxDelaySamples);
        void write(float l, float r);
        void read(float delaySamples, float& outL, float& outR); // Catmull-Rom cubic
        void setAzimuthOffsetSamples(float s) { azimuthOffset = s; }
        void reset();
        int getSize() const { return size; }
    private:
        juce::AudioBuffer<float> buf; // 2 x size
        int writePos = 0;
        int size = 0;
        float azimuthOffset = 0.0f; // R channel additional delay
        float readAt(int ch, float idx) const; // cubic interp
    } delay;

    // Head bump shelf
    juce::dsp::IIR::Filter<float> headBumpL, headBumpR;

    // Hiss generator
    juce::Random rnd;
    juce::dsp::IIR::Filter<float> hissBP_L, hissBP_R;
    juce::dsp::IIR::Filter<float> hissHF_L, hissHF_R;

    // Scatter buffer
    struct ScatterBuffer {
        void prepare(double sr, int maxSamples = 2 * 48000);
        void reset();
        void push(float l, float r);
        void process(juce::AudioBuffer<float>& buffer, float mix, int mode, int sizeIndex, double bpm, bool& active, int& state);
        int capacity = 0;
        double sampleRate = 44100.0;
        int writePos = 0;
        juce::AudioBuffer<float> buf; // 2 x capacity
        // TapeStop state
        float tapeRate = 1.0f;
        int tapesamp = 0;
    } scatter;

    // Host BPM cache
    double lastKnownBpm = 120.0;

    // Scope FIFO
    juce::AbstractFifo scopeFifo { 2048 };
    juce::AudioBuffer<float> scopeBuffer { 1, 2048 };

    // Bypass
    std::atomic<bool> tapeBypassed { false };
    std::atomic<bool> scatterBypassed { false };

    // Helpers
    void updateFilters(double sr);

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(Cassette404AudioProcessor)
};

} // namespace cassette404