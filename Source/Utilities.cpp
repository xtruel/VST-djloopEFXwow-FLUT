#include "Utilities.h"

namespace cassette404 { namespace util {

juce::dsp::IIR::Coefficients<float>::Ptr BiquadDesign::makeLowShelf(float sr, float freq, float Q, float gainDB)
{
    return juce::dsp::IIR::Coefficients<float>::makeLowShelf(sr, freq, Q, juce::Decibels::decibelsToGain(gainDB));
}

juce::dsp::IIR::Coefficients<float>::Ptr BiquadDesign::makeBandPass(float sr, float freq, float Q)
{
    return juce::dsp::IIR::Coefficients<float>::makeBandPass(sr, freq, Q);
}

juce::dsp::IIR::Coefficients<float>::Ptr BiquadDesign::makeHighShelf(float sr, float freq, float Q, float gainDB)
{
    return juce::dsp::IIR::Coefficients<float>::makeHighShelf(sr, freq, Q, juce::Decibels::decibelsToGain(gainDB));
}

juce::dsp::IIR::Coefficients<float>::Ptr BiquadDesign::makeTilt(float sr, float pivotHz, float tiltDB)
{
    // Simple tilt using low-shelf up and high-shelf down around pivot
    // Positive tiltDB means boost highs and cut lows proportionally
    float highGain = juce::jlimit(-12.0f, 12.0f, tiltDB);
    float lowGain  = -highGain * 0.6f; // slightly asymmetrical
    // We'll combine two filters in the processor (set coefficients individually)
    return juce::dsp::IIR::Coefficients<float>::makeHighShelf(sr, pivotHz, 0.707f, juce::Decibels::decibelsToGain(highGain));
}

}} // namespace cassette404::util