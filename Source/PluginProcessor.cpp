#include "PluginProcessor.h"
#include "PluginEditor.h"

VariMu670AudioProcessor::VariMu670AudioProcessor()
    : AudioProcessor (BusesProperties()
                        .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
                        .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "Parameters", createParameterLayout()),
      presetManager (apvts)
{
}

VariMu670AudioProcessor::~VariMu670AudioProcessor() {}

juce::AudioProcessorValueTreeState::ParameterLayout VariMu670AudioProcessor::createParameterLayout()
{
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> params;

    params.push_back (std::make_unique<juce::AudioParameterChoice> (
        juce::ParameterID { "model", 1 }, "Emulacion",
        juce::StringArray { "FAIR-670", "MAN-MU", "U-176", "AL-436", "STA-LVL" }, 0));

    params.push_back (std::make_unique<juce::AudioParameterChoice> (
        juce::ParameterID { "oversampling", 1 }, "Oversampling HQ",
        juce::StringArray { "2x", "4x", "8x", "16x" }, 3)); // Default 16x Ultra Mastering

    params.push_back (std::make_unique<juce::AudioParameterBool> (
        juce::ParameterID { "limit", 1 }, "Modo Limit", false));

    params.push_back (std::make_unique<juce::AudioParameterBool> (
        juce::ParameterID { "ms_mode", 1 }, "Mid/Side", false));

    params.push_back (std::make_unique<juce::AudioParameterBool> (
        juce::ParameterID { "auto_rel", 1 }, "Dual Release", true));

    params.push_back (std::make_unique<juce::AudioParameterBool> (
        juce::ParameterID { "analog_on", 1 }, "Analog Drift/Noise", true));

    params.push_back (std::make_unique<juce::AudioParameterBool> (
        juce::ParameterID { "bypass", 1 }, "Bypass", false));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "input", 1 }, "Input",
        juce::NormalisableRange<float> (-12.0f, 24.0f, 0.1f), 0.0f,
        juce::AudioParameterFloatAttributes().withLabel ("dB")));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "thresh", 1 }, "Threshold",
        juce::NormalisableRange<float> (-36.0f, 0.0f, 0.5f), -14.0f,
        juce::AudioParameterFloatAttributes().withLabel ("dB")));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "bias", 1 }, "DC Bias",
        juce::NormalisableRange<float> (0.0f, 100.0f, 1.0f), 45.0f,
        juce::AudioParameterFloatAttributes().withLabel ("%")));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "sc_hpf", 1 }, "SC HPF",
        juce::NormalisableRange<float> (20.0f, 250.0f, 1.0f, 0.5f), 80.0f,
        juce::AudioParameterFloatAttributes().withLabel ("Hz")));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "attack", 1 }, "Attack",
        juce::NormalisableRange<float> (1.0f, 100.0f, 0.5f, 0.5f), 15.0f,
        juce::AudioParameterFloatAttributes().withLabel ("ms")));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "release", 1 }, "Release",
        juce::NormalisableRange<float> (50.0f, 1500.0f, 1.0f, 0.5f), 250.0f,
        juce::AudioParameterFloatAttributes().withLabel ("ms")));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "headroom", 1 }, "Headroom",
        juce::NormalisableRange<float> (-24.0f, -6.0f, 0.5f), -18.0f,
        juce::AudioParameterFloatAttributes().withLabel ("dB")));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "warmth", 1 }, "Tube Drive",
        juce::NormalisableRange<float> (0.0f, 100.0f, 1.0f), 35.0f,
        juce::AudioParameterFloatAttributes().withLabel ("%")));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "iron", 1 }, "Trafo Iron",
        juce::NormalisableRange<float> (0.0f, 100.0f, 1.0f), 45.0f,
        juce::AudioParameterFloatAttributes().withLabel ("%")));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "air", 1 }, "Trafo Air",
        juce::NormalisableRange<float> (-3.0f, 6.0f, 0.1f), 0.8f,
        juce::AudioParameterFloatAttributes().withLabel ("dB")));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "mix", 1 }, "Mix",
        juce::NormalisableRange<float> (0.0f, 100.0f, 1.0f), 100.0f,
        juce::AudioParameterFloatAttributes().withLabel ("%")));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "output", 1 }, "Output",
        juce::NormalisableRange<float> (-12.0f, 24.0f, 0.1f), 0.0f,
        juce::AudioParameterFloatAttributes().withLabel ("dB")));

    return { params.begin(), params.end() };
}

juce::AudioProcessorParameter* VariMu670AudioProcessor::getBypassParameter() const
{
    return apvts.getParameter ("bypass");
}

const juce::String VariMu670AudioProcessor::getName() const { return JucePlugin_Name; }
bool VariMu670AudioProcessor::acceptsMidi() const { return false; }
bool VariMu670AudioProcessor::producesMidi() const { return false; }
bool VariMu670AudioProcessor::isMidiEffect() const { return false; }
double VariMu670AudioProcessor::getTailLengthSeconds() const { return 0.0; }

int VariMu670AudioProcessor::getNumPrograms() { return 1; }
int VariMu670AudioProcessor::getCurrentProgram() { return 0; }
void VariMu670AudioProcessor::setCurrentProgram (int) {}
const juce::String VariMu670AudioProcessor::getProgramName (int) { return {}; }
void VariMu670AudioProcessor::changeProgramName (int, const juce::String&) {}

void VariMu670AudioProcessor::reconfigureAnalogRate (double osRate, int modelIdx)
{
    const auto cp = AnalogDSP::getCircuitProfile (modelIdx);

    inTrafoL.prepare  (osRate, cp.inBumpFreq,  cp.inBumpDb,  cp.hfRolloffHz);
    inTrafoR.prepare  (osRate, cp.inBumpFreq,  cp.inBumpDb,  cp.hfRolloffHz);
    outTrafoL.prepare (osRate, cp.outBumpFreq, cp.outBumpDb, cp.hfRolloffHz * 1.15);
    outTrafoR.prepare (osRate, cp.outBumpFreq, cp.outBumpDb, cp.hfRolloffHz * 1.15);

    tubeCellA.prepare (osRate);
    tubeCellB.prepare (osRate);
    floorL.prepare    (osRate, 1ULL);
    floorR.prepare    (osRate, 2ULL);

    inputGainSmooth.reset     (osRate, 0.02);
    outputGainSmooth.reset    (osRate, 0.02);
    warmthSmooth.reset        (osRate, 0.02);
    ironSmooth.reset          (osRate, 0.02);
    mixSmooth.reset           (osRate, 0.02);
    threshSmooth.reset        (osRate, 0.02);
    biasSmooth.reset          (osRate, 0.02);
    headroomDriveSmooth.reset (osRate, 0.02);
    activeSmooth.reset        (osRate, 0.015);

    lastScFreq   = -1.0;
    lastAirDb    = -999.0;
    lastModelIdx = modelIdx;
}

void VariMu670AudioProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    baseSampleRate = sampleRate;
    maxBlockSize   = std::max (64, samplesPerBlock);

    doubleBuffer.setSize (2, maxBlockSize, false, true, true);

    // Pre-allocate 2x, 4x, 8x, and 16x Linear-Phase FIR Equiripple Oversamplers (64-bit)
    using OS = juce::dsp::Oversampling<double>;
    for (size_t i = 0; i < 4; ++i)
    {
        oversamplers[i] = std::make_unique<OS> (
            2,
            static_cast<size_t> (i + 1), // 1->2x, 2->4x, 3->8x, 4->16x
            OS::filterHalfBandFIREquiripple,
            true,
            true
        );
        oversamplers[i]->initProcessing (static_cast<size_t> (maxBlockSize));
        oversamplers[i]->reset();
    }

    inTrafoL.reset();  inTrafoR.reset();
    outTrafoL.reset(); outTrafoR.reset();
    tubeCellA.reset(); tubeCellB.reset();
    detectorA.reset(); detectorB.reset();
    scHpfA.reset();    scHpfB.reset();
    airShelfL.reset(); airShelfR.reset();
    fbA = fbB = 0.0;

    const int osIdx    = std::clamp (static_cast<int> (std::round (apvts.getRawParameterValue ("oversampling")->load())), 0, 3);
    const int modelIdx = std::clamp (static_cast<int> (std::round (apvts.getRawParameterValue ("model")->load())), 0, 4);
    activeOsIndex = osIdx;

    const double osFactor = static_cast<double> (oversamplers[static_cast<size_t> (osIdx)]->getOversamplingFactor());
    reconfigureAnalogRate (baseSampleRate * osFactor, modelIdx);
    activeSmooth.setCurrentAndTargetValue (apvts.getRawParameterValue ("bypass")->load() > 0.5f ? 0.0 : 1.0);

    setLatencySamples (static_cast<int> (std::round (oversamplers[static_cast<size_t> (osIdx)]->getLatencyInSamples())));

    currentGrDb.store  (0.0f,   std::memory_order_relaxed);
    currentInDb.store  (-60.0f, std::memory_order_relaxed);
    currentOutDb.store (-60.0f, std::memory_order_relaxed);
}

void VariMu670AudioProcessor::releaseResources() {}

#ifndef JucePlugin_PreferredChannelConfigurations
bool VariMu670AudioProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    if (layouts.getMainOutputChannelSet() != juce::AudioChannelSet::mono()
     && layouts.getMainOutputChannelSet() != juce::AudioChannelSet::stereo())
        return false;

    if (layouts.getMainOutputChannelSet() != layouts.getMainInputChannelSet())
        return false;

    return true;
}
#endif

void VariMu670AudioProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;

    const int numChannels = buffer.getNumChannels();
    const int numSamples  = buffer.getNumSamples();
    if (numChannels == 0 || numSamples == 0)
        return;

    if (numSamples > doubleBuffer.getNumSamples())
        doubleBuffer.setSize (2, numSamples, false, false, true);

    const int    modelIdx = std::clamp (static_cast<int> (std::round (apvts.getRawParameterValue ("model")->load())), 0, 4);
    const int    osIdx    = std::clamp (static_cast<int> (std::round (apvts.getRawParameterValue ("oversampling")->load())), 0, 3);
    const bool   limitOn  = apvts.getRawParameterValue ("limit")->load() > 0.5f;
    const bool   msOn     = (apvts.getRawParameterValue ("ms_mode")->load() > 0.5f) && (numChannels > 1);
    const bool   autoRel  = apvts.getRawParameterValue ("auto_rel")->load() > 0.5f;
    const bool   analogOn = apvts.getRawParameterValue ("analog_on")->load() > 0.5f;
    const bool   bypassed = apvts.getRawParameterValue ("bypass")->load() > 0.5f;

    const double inDb     = static_cast<double> (apvts.getRawParameterValue ("input")->load());
    const double threshDb = static_cast<double> (apvts.getRawParameterValue ("thresh")->load());
    const double biasPct  = static_cast<double> (apvts.getRawParameterValue ("bias")->load()) * 0.01;
    const double scFreq   = static_cast<double> (apvts.getRawParameterValue ("sc_hpf")->load());
    const double attMs    = static_cast<double> (apvts.getRawParameterValue ("attack")->load());
    const double relMs    = static_cast<double> (apvts.getRawParameterValue ("release")->load());
    const double hrDb     = static_cast<double> (apvts.getRawParameterValue ("headroom")->load());
    const double warmth   = static_cast<double> (apvts.getRawParameterValue ("warmth")->load()) * 0.01;
    const double iron     = static_cast<double> (apvts.getRawParameterValue ("iron")->load()) * 0.01;
    const double airDb    = static_cast<double> (apvts.getRawParameterValue ("air")->load());
    const double mix      = static_cast<double> (apvts.getRawParameterValue ("mix")->load()) * 0.01;
    const double outDb    = static_cast<double> (apvts.getRawParameterValue ("output")->load());

    currentBypassed.store (bypassed, std::memory_order_relaxed);

    auto& os = *oversamplers[static_cast<size_t> (osIdx)];
    const double osFactor = static_cast<double> (os.getOversamplingFactor());
    const double osRate   = baseSampleRate * osFactor;

    if (osIdx != activeOsIndex)
    {
        activeOsIndex = osIdx;
        os.reset();
        reconfigureAnalogRate (osRate, modelIdx);
        setLatencySamples (static_cast<int> (std::round (os.getLatencyInSamples())));
    }
    else if (modelIdx != lastModelIdx)
    {
        reconfigureAnalogRate (osRate, modelIdx);
    }

    const auto cp = AnalogDSP::getCircuitProfile (modelIdx);

    if (std::abs (scFreq - lastScFreq) > 0.01)
    {
        scHpfA.setHighPass (scFreq, 0.7071, osRate);
        scHpfB.setHighPass (scFreq, 0.7071, osRate);
        lastScFreq = scFreq;
    }

    if (std::abs (airDb - lastAirDb) > 0.01)
    {
        airShelfL.setHighShelf (cp.airFreqHz, airDb, osRate);
        airShelfR.setHighShelf (cp.airFreqHz, airDb, osRate);
        lastAirDb = airDb;
    }

    // Headroom calibration: -18 dB = unity reference; raising toward -6 dB pushes internal analog stages hotter while compensating output level
    const double hrOffsetDb = hrDb - (-18.0);
    headroomDriveSmooth.setTargetValue (juce::Decibels::decibelsToGain (hrOffsetDb));

    inputGainSmooth.setTargetValue  (juce::Decibels::decibelsToGain (inDb));
    outputGainSmooth.setTargetValue (juce::Decibels::decibelsToGain (outDb));
    warmthSmooth.setTargetValue     (warmth);
    ironSmooth.setTargetValue       (iron);
    mixSmooth.setTargetValue        (mix);
    threshSmooth.setTargetValue     (threshDb);
    biasSmooth.setTargetValue       (biasPct);
    activeSmooth.setTargetValue     (bypassed ? 0.0 : 1.0);

    const float* inL = buffer.getReadPointer (0);
    const float* inR = (numChannels > 1) ? buffer.getReadPointer (1) : inL;
    double* dL = doubleBuffer.getWritePointer (0);
    double* dR = doubleBuffer.getWritePointer (1);

    double inPeak = 0.0;
    for (int i = 0; i < numSamples; ++i)
    {
        dL[i] = static_cast<double> (inL[i]);
        dR[i] = static_cast<double> (inR[i]);
        inPeak = std::max (inPeak, std::max (std::abs (dL[i]), std::abs (dR[i])));
    }
    currentInDb.store (static_cast<float> (juce::Decibels::gainToDecibels (inPeak, -60.0)), std::memory_order_relaxed);

    juce::dsp::AudioBlock<double> baseBlock (doubleBuffer.getArrayOfWritePointers(), 2, static_cast<size_t> (numSamples));
    auto osBlock = os.processSamplesUp (baseBlock);

    double* osL = osBlock.getChannelPointer (0);
    double* osR = osBlock.getChannelPointer (1);
    const size_t osNumSamples = osBlock.getNumSamples();

    const double effAttSec  = std::max (0.0005, (attMs * 0.001) * cp.attScale * (limitOn ? 0.60 : 1.0));
    const double effRelSec  = std::max (0.005,  (relMs * 0.001) * cp.relScale);
    const double slowRelSec = effRelSec * cp.slowRelMult;

    const double attCoeff     = std::exp (-1.0 / (effAttSec  * osRate));
    const double fastRelCoeff = std::exp (-1.0 / (effRelSec  * osRate));
    const double slowRelCoeff = std::exp (-1.0 / (slowRelSec * osRate));
    const double rmsCoeff     = std::exp (-1.0 / (0.012      * osRate));

    const double chBTolDb = (numChannels > 1 && ! msOn && analogOn) ? cp.lrTolerance : 0.0;

    auto computeVariMuGrDb = [&] (double envVal, double thr, double bias01) noexcept -> double
    {
        const double envDb = 20.0 * std::log10 (std::max (envVal, 1.0e-6));
        const double over  = std::max (0.0, envDb - thr);
        const double knee  = std::max (1.4, cp.kneeFactor * (1.45 - 0.85 * bias01) * (limitOn ? 0.42 : 1.0));
        const double slope = limitOn ? 1.14 : 0.92;
        return -slope * (over * over) / (over + knee);
    };

    double blockMinGrDb = 0.0;

    for (size_t i = 0; i < osNumSamples; ++i)
    {
        const double inG   = inputGainSmooth.getNextValue();
        const double outG  = outputGainSmooth.getNextValue();
        const double wrm   = warmthSmooth.getNextValue();
        const double irn   = ironSmooth.getNextValue();
        const double mx    = mixSmooth.getNextValue();
        const double thr   = threshSmooth.getNextValue();
        const double bs    = biasSmooth.getNextValue();
        const double hrG   = headroomDriveSmooth.getNextValue();
        const double invHr = 1.0 / hrG;
        const double act   = activeSmooth.getNextValue();

        const double dryL = osL[i];
        const double dryR = osR[i];

        double driftL = 0.0, driftR = 0.0;
        double noiseL = 0.0, noiseR = 0.0;
        if (analogOn)
        {
            noiseL = floorL.processFloor (cp.noiseGain, driftL);
            noiseR = floorR.processFloor (cp.noiseGain, driftR);
        }

        // 1. Input Gain + Headroom Drive + Input Transformer Core
        const double xL = inTrafoL.process (dryL * inG * hrG + noiseL, irn, cp.coreDrive, cp.hystAmount);
        const double xR = inTrafoR.process (dryR * inG * hrG + noiseR, irn, cp.coreDrive, cp.hystAmount);

        double compL = 0.0, compR = 0.0;
        double sampleGrDb = 0.0;

        if (! msOn)
        {
            const double scL = scHpfA.process (fbA);
            const double scR = scHpfB.process (fbB);
            const double detIn = (std::abs (scL) >= std::abs (scR)) ? scL : scR;

            const double env = detectorA.process (detIn, attCoeff, fastRelCoeff, slowRelCoeff, rmsCoeff, cp.rmsBlend, autoRel);
            const double grA = computeVariMuGrDb (env, thr, bs);
            const double grB = computeVariMuGrDb (env, thr + chBTolDb, bs);
            sampleGrDb = grA;

            fbA = tubeCellA.process (xL, juce::Decibels::decibelsToGain (grA), wrm, cp.tubeDriveScale, cp.tubeBiasAsym, cp.sagDepth, driftL);
            fbB = tubeCellB.process (xR, juce::Decibels::decibelsToGain (grB), wrm, cp.tubeDriveScale, cp.tubeBiasAsym, cp.sagDepth, driftR);
            compL = fbA;
            compR = fbB;
        }
        else
        {
            constexpr double invSqrt2 = 0.7071067811865475;
            const double midIn  = (xL + xR) * invSqrt2;
            const double sideIn = (xL - xR) * invSqrt2;

            const double envM = detectorA.process (scHpfA.process (fbA), attCoeff, fastRelCoeff, slowRelCoeff, rmsCoeff, cp.rmsBlend, autoRel);
            const double envS = detectorB.process (scHpfB.process (fbB), attCoeff, fastRelCoeff, slowRelCoeff, rmsCoeff, cp.rmsBlend, autoRel);

            const double grM = computeVariMuGrDb (envM, thr, bs);
            const double grS = computeVariMuGrDb (envS, thr, bs);
            sampleGrDb = std::min (grM, grS);

            fbA = tubeCellA.process (midIn,  juce::Decibels::decibelsToGain (grM), wrm, cp.tubeDriveScale, cp.tubeBiasAsym, cp.sagDepth, driftL);
            fbB = tubeCellB.process (sideIn, juce::Decibels::decibelsToGain (grS), wrm, cp.tubeDriveScale, cp.tubeBiasAsym, cp.sagDepth, driftR);

            compL = (fbA + fbB) * invSqrt2;
            compR = (fbA - fbB) * invSqrt2;
        }

        if (! bypassed && sampleGrDb < blockMinGrDb)
            blockMinGrDb = sampleGrDb;

        // 4. Analog Crosstalk + Output Transformer + Trafo Air + Headroom Output Compensation
        const double xt = analogOn ? (cp.crosstalk * (0.4 + 0.6 * irn)) : 0.0;
        const double preOutL = compL + compR * xt;
        const double preOutR = compR + compL * xt;

        const double wetL = airShelfL.process (outTrafoL.process (preOutL, irn * 0.85, cp.coreDrive * 0.9, cp.hystAmount * 0.8)) * invHr;
        const double wetR = airShelfR.process (outTrafoR.process (preOutR, irn * 0.85, cp.coreDrive * 0.9, cp.hystAmount * 0.8)) * invHr;

        // 5. Phase-Aligned Parallel Mix + Output Gain + Click-Free Bypass
        const double procL = (dryL * (1.0 - mx) + wetL * mx) * outG;
        const double procR = (dryR * (1.0 - mx) + wetR * mx) * outG;

        osL[i] = dryL * (1.0 - act) + procL * act;
        osR[i] = dryR * (1.0 - act) + procR * act;
    }

    os.processSamplesDown (baseBlock);

    float* outL = buffer.getWritePointer (0);
    float* outR = (numChannels > 1) ? buffer.getWritePointer (1) : nullptr;
    double outPeak = 0.0;

    for (int i = 0; i < numSamples; ++i)
    {
        outL[i] = static_cast<float> (dL[i]);
        outPeak = std::max (outPeak, std::abs (dL[i]));
        if (outR != nullptr)
        {
            outR[i] = static_cast<float> (dR[i]);
            outPeak = std::max (outPeak, std::abs (dR[i]));
        }
    }

    currentGrDb.store  (bypassed ? 0.0f : static_cast<float> (blockMinGrDb), std::memory_order_relaxed);
    currentOutDb.store (static_cast<float> (juce::Decibels::gainToDecibels (outPeak, -60.0)), std::memory_order_relaxed);
}

bool VariMu670AudioProcessor::hasEditor() const { return true; }

juce::AudioProcessorEditor* VariMu670AudioProcessor::createEditor()
{
    return new VariMu670AudioProcessorEditor (*this);
}

void VariMu670AudioProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    std::unique_ptr<juce::XmlElement> xml (state.createXml());
    copyXmlToBinary (*xml, destData);
}

void VariMu670AudioProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    std::unique_ptr<juce::XmlElement> xmlState (getXmlFromBinary (data, sizeInBytes));
    if (xmlState != nullptr && xmlState->hasTagName (apvts.state.getType()))
        apvts.replaceState (juce::ValueTree::fromXml (*xmlState));
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new VariMu670AudioProcessor();
}
