#pragma once
#include <JuceHeader.h>

namespace cassette404 {

namespace util {

// Biquad design helpers
struct BiquadDesign {
    static juce::dsp::IIR::Coefficients<float>::Ptr makeLowShelf(float sr, float freq, float Q, float gainDB);
    static juce::dsp::IIR::Coefficients<float>::Ptr makeBandPass(float sr, float freq, float Q);
    static juce::dsp::IIR::Coefficients<float>::Ptr makeHighShelf(float sr, float freq, float Q, float gainDB);
    static juce::dsp::IIR::Coefficients<float>::Ptr makeTilt(float sr, float pivotHz, float tiltDB);
};

// Catmull-Rom cubic interpolation
inline float catmullRom(const float* x, int size, float idx)
{
    // idx may be fractional, wrap safely
    int i1 = (int) std::floor(idx);
    int i0 = (i1 - 1 + size) % size;
    int i2 = (i1 + 1) % size;
    int i3 = (i1 + 2) % size;
    float t = idx - (float)i1;
    auto p0 = x[i0];
    auto p1 = x[i1];
    auto p2 = x[i2];
    auto p3 = x[i3];
    float t2 = t * t;
    float t3 = t2 * t;
    return 0.5f * ((2.0f * p1) + (-p0 + p2) * t + (2.0f*p0 - 5.0f*p1 + 4.0f*p2 - p3) * t2 + (-p0 + 3.0f*p1 - 3.0f*p2 + p3) * t3);
}

// Simple 1st-order lowpass for random drift
struct OnePoleLP {
    void setAlpha(float a) { alpha = juce::jlimit(0.0f, 1.0f, a); }
    float process(float x) { z = z + alpha * (x - z); return z; }
    void reset(float v = 0.0f) { z = v; }
    float z { 0.0f }, alpha { 0.001f };
};

} // namespace util

} // namespace cassette404