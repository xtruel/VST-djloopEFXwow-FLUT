#include "PluginProcessor.h"
#include "PluginEditor.h"
#include "Utilities.h"
#include "Presets.h"

namespace cassette404 {

enum ScatterMode { Off = 0, Stutter = 1, Reverse = 2, TapeStop = 3 };
enum ScatterSizeIndex { S_16=0, S_8, S_4, S_2, S_1, S_2b };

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

//==============================================================================
Cassette404AudioProcessor::Cassette404AudioProcessor()
#ifndef JucePlugin_PreferredChannelConfigurations
    : AudioProcessor(BusesProperties()
                     .withInput ("Input", juce::AudioChannelSet::stereo(), true)
                     .withOutput("Output", juce::AudioChannelSet::stereo(), true))
#endif
{
}

Cassette404AudioProcessor::~Cassette404AudioProcessor() = default;

//==============================================================================
bool Cassette404AudioProcessor::isBusesLayoutSupported(const BusesLayout& layouts) const
{
    if (layouts.getMainOutputChannelSet() != juce::AudioChannelSet::stereo())
        return false;
    if (layouts.getMainInputChannelSet() != juce::AudioChannelSet::stereo())
        return false;
    return true;
}

void Cassette404AudioProcessor::prepareToPlay(double sampleRate, int samplesPerBlock)
{
    juce::ignoreUnused(samplesPerBlock);
    auto sr = (float) sampleRate;

    rmsLevelL.reset(sr, 0.5f);
    rmsLevelR.reset(sr, 0.5f);

    // Smoothing setup
    auto setSmooth = [sr](Smooth& s, float v){ s.v.reset(sr, 0.05f); s.v.setCurrentAndTargetValue(v); };
    setSmooth(driveDB, 6.0f);
    setSmooth(wowDepthMs, 5.0f);
    setSmooth(wowRateHz, 0.4f);
    setSmooth(flutterDepthMs, 0.6f);
    setSmooth(flutterRateHz, 8.0f);
    setSmooth(headBumpDB, 3.0f);
    setSmooth(mixPct, 60.0f);
    setSmooth(hissDB, -48.0f);
    setSmooth(scatterMixPct, 50.0f);

    // Filters
    preEmphasisL.reset(); preEmphasisR.reset();
    headBumpL.reset(); headBumpR.reset();
    hissBP_L.reset(); hissBP_R.reset();
    hissHF_L.reset(); hissHF_R.reset();

    updateFilters(sampleRate);

    // Delay line for wow/flutter up to 50ms
    delay.prepare((int) std::ceil(0.05 * sampleRate) + 8);

    // Scatter buffer 2s
    scatter.prepare(sampleRate, (int) (2.0 * sampleRate));

    // Scope
    scopeBuffer.clear();
}

void Cassette404AudioProcessor::releaseResources() {}

void Cassette404AudioProcessor::updateFilters(double sr)
{
    auto pre = util::BiquadDesign::makeHighShelf((float)sr, 3000.0f, 0.707f, 4.0f);
    *preEmphasisL.coefficients = *pre;
    *preEmphasisR.coefficients = *pre;

    auto hb = util::BiquadDesign::makeLowShelf((float)sr, 95.0f, 0.707f, 0.0f);
    *headBumpL.coefficients = *hb;
    *headBumpR.coefficients = *hb;

    auto bp = util::BiquadDesign::makeBandPass((float)sr, 7000.0f, 1.0f);
    *hissBP_L.coefficients = *bp;
    *hissBP_R.coefficients = *bp;
    auto hf = util::BiquadDesign::makeHighShelf((float)sr, 9000.0f, 0.707f, 2.0f);
    *hissHF_L.coefficients = *hf;
    *hissHF_R.coefficients = *hf;
}

// DelayLine implementation
void Cassette404AudioProcessor::DelayLine::prepare(int maxDelaySamples)
{
    size = juce::jmax(256, maxDelaySamples + 8);
    buf.setSize(2, size);
    buf.clear();
    writePos = 0;
}

void Cassette404AudioProcessor::DelayLine::reset()
{
    buf.clear();
    writePos = 0;
}

void Cassette404AudioProcessor::DelayLine::write(float l, float r)
{
    buf.setSample(0, writePos, l);
    buf.setSample(1, writePos, r);
    writePos = (writePos + 1) % size;
}

float Cassette404AudioProcessor::DelayLine::readAt(int ch, float idx) const
{
    const float* x = buf.getReadPointer(ch);
    // wrap idx into [0,size)
    while (idx < 0) idx += size;
    while (idx >= size) idx -= size;
    return util::catmullRom(x, size, idx);
}

void Cassette404AudioProcessor::DelayLine::read(float delaySamples, float& outL, float& outR)
{
    // read position is writePos - delaySamples
    float readIdx = (float) writePos - delaySamples;
    float readIdxR = readIdx - azimuthOffset; // slight extra delay for R
    outL = readAt(0, readIdx);
    outR = readAt(1, readIdxR);
}

// Scatter buffer implementation
void Cassette404AudioProcessor::ScatterBuffer::prepare(double sr, int maxSamples)
{
    sampleRate = sr;
    capacity = juce::jmax(1, maxSamples);
    buf.setSize(2, capacity);
    buf.clear();
    writePos = 0;
    tapeRate = 1.0f; tapesamp = 0;
}

void Cassette404AudioProcessor::ScatterBuffer::reset()
{
    buf.clear();
    writePos = 0;
    tapeRate = 1.0f; tapesamp = 0;
}

void Cassette404AudioProcessor::ScatterBuffer::push(float l, float r)
{
    buf.setSample(0, writePos, l);
    buf.setSample(1, writePos, r);
    writePos = (writePos + 1) % capacity;
}

void Cassette404AudioProcessor::ScatterBuffer::process(juce::AudioBuffer<float>& buffer, float mix, int mode, int sizeIndex, double bpm, bool& active, int& state)
{
    if (mix <= 0.0001f || mode == ScatterMode::Off) return;

    // determine window length in beats
    const double tempo = bpm > 0.0 ? bpm : 120.0;
    double beatDur = 60.0 / tempo; // seconds/beat
    double beats = 0.125;
    switch (sizeIndex) {
        case 0: beats = 1.0/16.0; break;
        case 1: beats = 1.0/8.0; break;
        case 2: beats = 1.0/4.0; break;
        case 3: beats = 1.0/2.0; break;
        case 4: beats = 1.0; break;
        case 5: beats = 2.0; break;
        default: break;
    }
    int windowSamples = (int) juce::jlimit(1.0, (double) capacity - 4.0, beats * beatDur * sampleRate);

    int start = writePos - windowSamples;
    while (start < 0) start += capacity;

    auto* l = buffer.getWritePointer(0);
    auto* r = buffer.getWritePointer(1);
    int n = buffer.getNumSamples();

    if (mode == ScatterMode::Stutter || mode == ScatterMode::Reverse)
    {
        for (int i = 0; i < n; ++i)
        {
            int pos = (start + (mode == ScatterMode::Stutter ? i : (windowSamples - 1 - (i % windowSamples)))) % capacity;
            float sl = buf.getSample(0, pos);
            float sr = buf.getSample(1, pos);
            l[i] = l[i] * (1.0f - mix) + sl * mix;
            r[i] = r[i] * (1.0f - mix) + sr * mix;
        }
    }
    else if (mode == ScatterMode::TapeStop)
    {
        // exponential ramp 1->0 over 300ms
        const int rampSamples = (int) (0.3 * sampleRate);
        for (int i = 0; i < n; ++i)
        {
            float t = (float) juce::jlimit(0, rampSamples, state) / (float) rampSamples;
            float rate = std::pow(0.001f, t); // exp towards 0
            tapeRate = rate;
            int offset = (int) (i * rate);
            int pos = (start + juce::jmin(offset, windowSamples-1)) % capacity;
            float sl = buf.getSample(0, pos);
            float sr2 = buf.getSample(1, pos);
            l[i] = l[i] * (1.0f - mix) + sl * mix;
            r[i] = r[i] * (1.0f - mix) + sr2 * mix;
            state++;
        }
        active = (state < (int)(0.3 * sampleRate));
    }
}

//==============================================================================
juce::AudioProcessorValueTreeState::ParameterLayout Cassette404AudioProcessor::createParameterLayout()
{
    using AP = juce::AudioParameterFloat;
    using AR = juce::NormalisableRange<float>;

    std::vector<std::unique_ptr<juce::RangedAudioParameter>> params;

    params.push_back(std::make_unique<AP>(PID_Drive, "Drive (dB)", AR{0.0f, 24.0f, 0.01f}, 6.0f));
    params.push_back(std::make_unique<AP>(PID_WowDepth, "Wow Depth (ms)", AR{0.0f, 20.0f, 0.001f}, 5.0f));
    params.push_back(std::make_unique<AP>(PID_WowRate, "Wow Rate (Hz)", AR{0.1f, 1.5f, 0.0001f}, 0.4f));
    params.push_back(std::make_unique<AP>(PID_FlutterDepth, "Flutter Depth (ms)", AR{0.0f, 3.0f, 0.001f}, 0.6f));
    params.push_back(std::make_unique<AP>(PID_FlutterRate, "Flutter Rate (Hz)", AR{5.0f, 12.0f, 0.0001f}, 8.0f));
    params.push_back(std::make_unique<AP>(PID_HeadBump, "Head Bump (dB)", AR{0.0f, 6.0f, 0.01f}, 3.0f));
    params.push_back(std::make_unique<AP>(PID_Mix, "Mix (%)", AR{0.0f, 100.0f, 0.01f}, 60.0f));
    params.push_back(std::make_unique<AP>(PID_Hiss, "Hiss (dB)", AR{-90.0f, -30.0f, 0.01f}, -48.0f));

    params.push_back(std::make_unique<juce::AudioParameterChoice>(PID_ScatterMode, "Scatter Mode", juce::StringArray{"Off","Stutter","Reverse","TapeStop"}, 0));
    params.push_back(std::make_unique<juce::AudioParameterChoice>(PID_ScatterSize, "Scatter Size", juce::StringArray{"1/16","1/8","1/4","1/2","1","2"}, 1));
    params.push_back(std::make_unique<AP>(PID_ScatterMix, "Scatter Mix (%)", AR{0.0f, 100.0f, 0.01f}, 50.0f));

    return { params.begin(), params.end() };
}

void Cassette404AudioProcessor::getStateInformation(juce::MemoryBlock& destData)
{
    if (auto xml = apvts.copyState().createXml())
        copyXmlToBinary(*xml, destData);
}

void Cassette404AudioProcessor::setStateInformation(const void* data, int sizeInBytes)
{
    if (auto xml = getXmlFromBinary(data, sizeInBytes))
        apvts.replaceState(juce::ValueTree::fromXml(*xml));
}

void Cassette404AudioProcessor::pushScope(const float* mono, int num) noexcept
{
    auto* dst = scopeBuffer.getWritePointer(0);
    int start1 = 0, size1 = 0, start2 = 0, size2 = 0;
    scopeFifo.prepareToWrite(num, start1, size1, start2, size2);
    if (size1 > 0)
        juce::FloatVectorOperations::copy(dst + start1, mono, size1);
    if (size2 > 0)
        juce::FloatVectorOperations::copy(dst + start2, mono + size1, size2);
    scopeFifo.finishedWrite(size1 + size2);
}

void Cassette404AudioProcessor::toggleScatterBypass()
{
    scatterBypassed.store(!scatterBypassed.load());
}

void Cassette404AudioProcessor::nextPreset() {}
void Cassette404AudioProcessor::prevPreset() {}

void Cassette404AudioProcessor::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;

    auto totalNumInputChannels  = getTotalNumInputChannels();
    auto totalNumOutputChannels = getTotalNumOutputChannels();

    for (auto i = totalNumInputChannels; i < totalNumOutputChannels; ++i)
        buffer.clear (i, 0, buffer.getNumSamples());

    const int n = buffer.getNumSamples();
    auto* l = buffer.getWritePointer(0);
    auto* r = buffer.getWritePointer(1);

    // Parameter reads (smoothed)
    float gDrive = juce::Decibels::decibelsToGain(driveDB.v.getNextValue());
    float mix = juce::jlimit(0.0f, 1.0f, mixPct.v.getNextValue() / 100.0f);
    float hbGain = headBumpDB.v.getNextValue();
    float wowDepthSamples = (wowDepthMs.v.getNextValue() / 1000.0f) * (float) getSampleRate();
    float wowRate = wowRateHz.v.getNextValue();
    float flutterDepthSamples = (flutterDepthMs.v.getNextValue() / 1000.0f) * (float) getSampleRate();
    float flutterRate = flutterRateHz.v.getNextValue();
    float hissDb = hissDB.v.getNextValue();

    // Head bump coefficients may change slowly with hbGain
    auto hb = util::BiquadDesign::makeLowShelf((float)getSampleRate(), 95.0f, 0.707f, hbGain);
    *headBumpL.coefficients = *hb;
    *headBumpR.coefficients = *hb;

    // Wow/flutter LFOs
    static float phaseWow = 0.0f, phaseFlutterA = 0.0f, phaseFlutterB = 0.0f;
    static float drift = 0.0f;
    static util::OnePoleLP driftLP; driftLP.setAlpha(0.001f);

    float sr = (float) getSampleRate();

    // Scatter params
    int scatterMode = (int) apvts.getRawParameterValue(PID_ScatterMode)->load();
    int scatterSize = (int) apvts.getRawParameterValue(PID_ScatterSize)->load();
    float scatterMix = juce::jlimit(0.0f, 1.0f, apvts.getRawParameterValue(PID_ScatterMix)->load() / 100.0f);

    // Host BPM
    if (auto* ph = getPlayHead()){
        if (auto positionInfo = ph->getPosition()){
            if (positionInfo->getBpm())
                lastKnownBpm = *positionInfo->getBpm();
        }
    }

    // Processing
    for (int i = 0; i < n; ++i)
    {
        float inL = l[i];
        float inR = r[i];

        float preL = preEmphasisL.processSample(inL);
        float preR = preEmphasisR.processSample(inR);

        // Saturation
        auto sat = [gDrive](float x){
            float y = std::tanh(gDrive * x) + 0.2f * x * x;
            return juce::jlimit(-1.2f, 1.2f, y);
        };
        float sL = sat(preL);
        float sR = sat(preR);

        // Wow/Flutter modulation depth in samples
        float wow = std::sin(2.0f * juce::MathConstants<float>::pi * phaseWow);
        phaseWow += wowRate / sr; if (phaseWow >= 1.0f) phaseWow -= 1.0f;

        float flA = std::sin(2.0f * juce::MathConstants<float>::pi * phaseFlutterA);
        float flB = std::sin(2.0f * juce::MathConstants<float>::pi * phaseFlutterB);
        phaseFlutterA += (flutterRate * 7.0f/8.0f) / sr; if (phaseFlutterA >= 1.0f) phaseFlutterA -= 1.0f;
        phaseFlutterB += (flutterRate * 9.5f/8.0f) / sr; if (phaseFlutterB >= 1.0f) phaseFlutterB -= 1.0f;

        float noise = juce::Random::getSystemRandom().nextFloat() * 2.0f - 1.0f;
        drift = driftLP.process(drift + 0.0001f * noise);

        float mod = wow * wowDepthSamples + (flA + flB) * 0.5f * flutterDepthSamples + drift * 0.2f * wowDepthSamples;
        float az = juce::jlimit(0.0f, 0.3f * (float) (getSampleRate() / 1000.0f), wowDepthSamples * 0.001f * (float) (getSampleRate() / 1000.0f));
        delay.setAzimuthOffsetSamples(az);

        delay.write(sL, sR);
        float dL, dR; delay.read(juce::jlimit(0.0f, 0.05f * sr, std::abs(mod)), dL, dR);

        // Head bump
        float hbL = headBumpL.processSample(dL);
        float hbR = headBumpR.processSample(dR);

        // Hiss
        float hiss = juce::Decibels::decibelsToGain(hissDb) * ((rnd.nextFloat() * 2.0f - 1.0f));
        float hissL = hissHF_L.processSample(hissBP_L.processSample(hiss));
        float hissR = hissHF_R.processSample(hissBP_R.processSample(hiss));

        float wetL = hbL + hissL;
        float wetR = hbR + hissR;

        float outL = inL * (1.0f - mix) + wetL * mix;
        float outR = inR * (1.0f - mix) + wetR * mix;

        // store to scatter buffer post tape-path
        scatter.push(outL, outR);

        l[i] = outL;
        r[i] = outR;

        // meters
        rmsLevelL.processSample(outL);
        rmsLevelR.processSample(outR);
        wowMeter.store(std::abs(mod) / (0.05f * sr));
        flutterMeter.store(std::abs((flA + flB) * 0.5f));
    }

    // Scatter processing on block
    if (!scatterBypassed.load())
    {
        static bool active = true; static int tsState = 0;
        scatter.process(buffer, scatterMix, scatterMode, scatterSize, lastKnownBpm, active, tsState);
        if (!active) { tsState = 0; active = true; }
    }
}

juce::AudioProcessorEditor* Cassette404AudioProcessor::createEditor()
{
    return new Cassette404AudioProcessorEditor(*this);
}

float Cassette404AudioProcessor::getRMSValue(const int channel) const
{
    if (channel == 0)
        return rmsLevelL.getCurrentRMS();
    if (channel == 1)
        return rmsLevelR.getCurrentRMS();
    return 0.f;
}

} // namespace cassette404

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new cassette404::Cassette404AudioProcessor();
}