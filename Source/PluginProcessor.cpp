#include "PluginProcessor.h"
#include "PluginEditor.h"

VariMu670AudioProcessor::VariMu670AudioProcessor()
    : AudioProcessor (BusesProperties()
                        .withInput  ("Input",     juce::AudioChannelSet::stereo(), true)
                        .withOutput ("Output",    juce::AudioChannelSet::stereo(), true)
                        .withInput  ("Sidechain", juce::AudioChannelSet::stereo(), false)),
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
        juce::ParameterID { "tube_type", 1 }, "Valvula",
        juce::StringArray { "6386", "6BC8", "6BA6" }, 0));

    params.push_back (std::make_unique<juce::AudioParameterChoice> (
        juce::ParameterID { "oversampling", 1 }, "Oversampling HQ",
        juce::StringArray { "2x", "4x", "8x", "16x" }, 3));

    params.push_back (std::make_unique<juce::AudioParameterBool> (
        juce::ParameterID { "limit", 1 }, "Modo Limit", false));

    params.push_back (std::make_unique<juce::AudioParameterBool> (
        juce::ParameterID { "ms_mode", 1 }, "Mid/Side", false));

    params.push_back (std::make_unique<juce::AudioParameterBool> (
        juce::ParameterID { "auto_rel", 1 }, "Dual Release", true));

    params.push_back (std::make_unique<juce::AudioParameterBool> (
        juce::ParameterID { "ext_sc", 1 }, "External Sidechain", false));

    params.push_back (std::make_unique<juce::AudioParameterBool> (
        juce::ParameterID { "sc_listen", 1 }, "Sidechain Listen", false));

    params.push_back (std::make_unique<juce::AudioParameterBool> (
        juce::ParameterID { "auto_gain", 1 }, "Auto Gain", false));

    params.push_back (std::make_unique<juce::AudioParameterBool> (
        juce::ParameterID { "clipper", 1 }, "Soft Clipper", false));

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

    autoGainCoeff = std::exp (-1.0 / (0.180 * osRate)); // Smooth 180 ms auto-makeup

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

    doubleBuffer.setSize   (2, maxBlockSize, false, true, true);
    scDoubleBuffer.setSize (2, maxBlockSize, false, true, true);

    using OS = juce::dsp::Oversampling<double>;
    for (size_t i = 0; i < 4; ++i)
    {
        oversamplers[i] = std::make_unique<OS> (
            2,
            static_cast<size_t> (i + 1), // 2x, 4x, 8x, 16x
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
    autoGainDbSmooth = 0.0;

    const int osIdx    = std::clamp (static_cast<int> (std::round (apvts.getRawParameterValue ("oversampling")->load())), 0, 3);
    const int modelIdx = std::clamp (static_cast<int> (std::round (apvts.getRawParameterValue ("model")->load())), 0, 4);
    activeOsIndex = osIdx;

    const double osFactor = static_cast<double> (oversamplers[static_cast<size_t> (osIdx)]->getOversamplingFactor());
    reconfigureAnalogRate (baseSampleRate * osFactor, modelIdx);
    activeSmooth.setCurrentAndTargetValue (apvts.getRawParameterValue ("bypass")->load() > 0.5f ? 0.0 : 1.0);

    setLatencySamples (static_cast<int> (std::round (oversamplers[static_cast<size_t> (osIdx)]->getLatencyInSamples())));

    currentGrLDb.store (0.0f,   std::memory_order_relaxed);
    currentGrRDb.store (0.0f,   std::memory_order_relaxed);
    currentInDb.store  (-60.0f, std::memory_order_relaxed);
    currentOutDb.store (-60.0f, std::memory_order_relaxed);
}

void VariMu670AudioProcessor::releaseResources() {}

#ifndef JucePlugin_PreferredChannelConfigurations
bool VariMu670AudioProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto mainIn  = layouts.getMainInputChannelSet();
    const auto mainOut = layouts.getMainOutputChannelSet();

    if (mainOut != juce::AudioChannelSet::mono() && mainOut != juce::AudioChannelSet::stereo())
        return false;

    if (mainIn != mainOut)
        return false;

    // Optional Sidechain input bus (Reason Rear Panel Sidechain / Any DAW Aux In)
    if (layouts.inputBuses.size() > 1)
    {
        const auto scIn = layouts.getChannelSet (true, 1);
        if (! scIn.isDisabled()
            && scIn != juce::AudioChannelSet::mono()
            && scIn != juce::AudioChannelSet::stereo())
            return false;
    }

    return true;
}
#endif

void VariMu670AudioProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;

    auto mainInOut = getBusBuffer (buffer, true, 0);
    const int numChannels = mainInOut.getNumChannels();
    const int numSamples  = mainInOut.getNumSamples();
    if (numChannels == 0 || numSamples == 0)
        return;

    if (numSamples > doubleBuffer.getNumSamples())
    {
        doubleBuffer.setSize   (2, numSamples, false, false, true);
        scDoubleBuffer.setSize (2, numSamples, false, false, true);
    }

    // Auxiliary Sidechain Bus (Bus 1 — Reason Rear Panel Sidechain In)
    bool hasExtScBus = false;
    juce::AudioBuffer<float> scBus;
    if (getBusCount (true) > 1 && getBus (true, 1)->isEnabled())
    {
        scBus = getBusBuffer (buffer, true, 1);
        hasExtScBus = (scBus.getNumChannels() > 0 && scBus.getNumSamples() == numSamples);
    }

    const int  modelIdx = std::clamp (static_cast<int> (std::round (apvts.getRawParameterValue ("model")->load())), 0, 4);
    const int  tubeIdx  = std::clamp (static_cast<int> (std::round (apvts.getRawParameterValue ("tube_type")->load())), 0, 2);
    const int  osIdx    = std::clamp (static_cast<int> (std::round (apvts.getRawParameterValue ("oversampling")->load())), 0, 3);

    const bool limitOn    = apvts.getRawParameterValue ("limit")->load() > 0.5f;
    const bool msOn       = (apvts.getRawParameterValue ("ms_mode")->load() > 0.5f) && (numChannels > 1);
    const bool autoRel    = apvts.getRawParameterValue ("auto_rel")->load() > 0.5f;
    const bool extScOn    = apvts.getRawParameterValue ("ext_sc")->load() > 0.5f;
    const bool scListenOn = apvts.getRawParameterValue ("sc_listen")->load() > 0.5f;
    const bool autoGainOn = apvts.getRawParameterValue ("auto_gain")->load() > 0.5f;
    const bool clipperOn  = apvts.getRawParameterValue ("clipper")->load() > 0.5f;
    const bool analogOn   = apvts.getRawParameterValue ("analog_on")->load() > 0.5f;
    const bool bypassed   = apvts.getRawParameterValue ("bypass")->load() > 0.5f;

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
    const int    osFactorInt = static_cast<int> (os.getOversamplingFactor());
    const double osFactor    = static_cast<double> (osFactorInt);
    const double osRate      = baseSampleRate * osFactor;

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
    const auto tp = AnalogDSP::getTubeProfile (tubeIdx);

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

    // Copy main audio -> 64-bit double buffer
    const float* inL = mainInOut.getReadPointer (0);
    const float* inR = (numChannels > 1) ? mainInOut.getReadPointer (1) : inL;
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

    // Copy external sidechain bus if enabled & present
    double* scLBuf = scDoubleBuffer.getWritePointer (0);
    double* scRBuf = scDoubleBuffer.getWritePointer (1);
    if (extScOn && hasExtScBus)
    {
        const float* extL = scBus.getReadPointer (0);
        const float* extR = (scBus.getNumChannels() > 1) ? scBus.getReadPointer (1) : extL;
        for (int i = 0; i < numSamples; ++i)
        {
            scLBuf[i] = static_cast<double> (extL[i]);
            scRBuf[i] = static_cast<double> (extR[i]);
        }
    }
    else
    {
        scDoubleBuffer.clear (0, numSamples);
    }

    // Upsample main audio to 64-bit 2x / 4x / 8x / 16x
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
        const double knee  = std::max (1.4, cp.kneeFactor * tp.kneeMult * (1.45 - 0.85 * bias01) * (limitOn ? 0.42 : 1.0));
        const double slope = limitOn ? 1.15 : 0.92;
        return -slope * (over * over) / (over + knee);
    };

    double blockMinGrLDb = 0.0;
    double blockMinGrRDb = 0.0;
    const double invOsFactor = 1.0 / osFactor;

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

        // Linearly interpolated external sidechain sample (from Reason rear cable)
        double extL = 0.0, extR = 0.0;
        if (extScOn && hasExtScBus)
        {
            const double pos = static_cast<double> (i) * invOsFactor;
            const int idx0 = std::min (numSamples - 1, static_cast<int> (pos));
            const int idx1 = std::min (numSamples - 1, idx0 + 1);
            const double frac = pos - static_cast<double> (idx0);
            extL = scLBuf[idx0] + frac * (scLBuf[idx1] - scLBuf[idx0]);
            extR = scRBuf[idx0] + frac * (scRBuf[idx1] - scRBuf[idx0]);
        }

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
        double grA = 0.0, grB = 0.0;
        double scListenL = 0.0, scListenR = 0.0;

        if (! msOn)
        {
            // Stereo Linked: Internal Feedback OR External Sidechain (Feedforward for Reverb Ducking!)
            const double scSrcL = extScOn ? extL : fbA;
            const double scSrcR = extScOn ? extR : fbB;

            const double scL = scHpfA.process (scSrcL);
            const double scR = scHpfB.process (scSrcR);
            scListenL = scL;
            scListenR = scR;

            const double detIn = (std::abs (scL) >= std::abs (scR)) ? scL : scR;
            const double env   = detectorA.process (detIn, attCoeff, fastRelCoeff, slowRelCoeff, rmsCoeff, cp.rmsBlend, autoRel);

            grA = computeVariMuGrDb (env, thr, bs);
            grB = computeVariMuGrDb (env, thr + chBTolDb, bs);

            fbA = tubeCellA.process (xL, juce::Decibels::decibelsToGain (grA), wrm, cp.tubeDriveScale, cp.tubeBiasAsym, cp.sagDepth, driftL, tp);
            fbB = tubeCellB.process (xR, juce::Decibels::decibelsToGain (grB), wrm, cp.tubeDriveScale, cp.tubeBiasAsym, cp.sagDepth, driftR, tp);
            compL = fbA;
            compR = fbB;
        }
        else
        {
            // Mid/Side (Lat/Vert) Independent Vari-Mu Compression
            constexpr double invSqrt2 = 0.7071067811865475;
            const double midIn  = (xL + xR) * invSqrt2;
            const double sideIn = (xL - xR) * invSqrt2;

            const double scSrcM = extScOn ? ((extL + extR) * invSqrt2) : fbA;
            const double scSrcS = extScOn ? ((extL - extR) * invSqrt2) : fbB;

            const double scM = scHpfA.process (scSrcM);
            const double scS = scHpfB.process (scSrcS);
            scListenL = (scM + scS) * invSqrt2;
            scListenR = (scM - scS) * invSqrt2;

            const double envM = detectorA.process (scM, attCoeff, fastRelCoeff, slowRelCoeff, rmsCoeff, cp.rmsBlend, autoRel);
            const double envS = detectorB.process (scS, attCoeff, fastRelCoeff, slowRelCoeff, rmsCoeff, cp.rmsBlend, autoRel);

            grA = computeVariMuGrDb (envM, thr, bs);
            grB = computeVariMuGrDb (envS, thr, bs);

            fbA = tubeCellA.process (midIn,  juce::Decibels::decibelsToGain (grA), wrm, cp.tubeDriveScale, cp.tubeBiasAsym, cp.sagDepth, driftL, tp);
            fbB = tubeCellB.process (sideIn, juce::Decibels::decibelsToGain (grB), wrm, cp.tubeDriveScale, cp.tubeBiasAsym, cp.sagDepth, driftR, tp);

            compL = (fbA + fbB) * invSqrt2;
            compR = (fbA - fbB) * invSqrt2;
        }

        if (! bypassed)
        {
            if (grA < blockMinGrLDb) blockMinGrLDb = grA;
            if (grB < blockMinGrRDb) blockMinGrRDb = grB;
        }

        // Smooth Auto-Gain Makeup (compensates average GR without pumping)
        const double targetAutoDb = autoGainOn ? std::clamp (-0.5 * (grA + grB) * 0.85, 0.0, 12.0) : 0.0;
        autoGainDbSmooth = autoGainCoeff * autoGainDbSmooth + (1.0 - autoGainCoeff) * targetAutoDb;
        const double autoMakeupLin = juce::Decibels::decibelsToGain (autoGainDbSmooth);

        // 4. Analog Crosstalk + Output Transformer + Trafo Air + Headroom Compensation
        const double xt = analogOn ? (cp.crosstalk * (0.4 + 0.6 * irn)) : 0.0;
        const double preOutL = compL + compR * xt;
        const double preOutR = compR + compL * xt;

        const double wetL = airShelfL.process (outTrafoL.process (preOutL, irn * 0.85, cp.coreDrive * 0.9, cp.hystAmount * 0.8)) * invHr * autoMakeupLin;
        const double wetR = airShelfR.process (outTrafoR.process (preOutR, irn * 0.85, cp.coreDrive * 0.9, cp.hystAmount * 0.8)) * invHr * autoMakeupLin;

        // 5. Phase-Aligned Parallel Mix + Output Gain + Optional Soft Clipper
        double procL = (dryL * (1.0 - mx) + wetL * mx) * outG;
        double procR = (dryR * (1.0 - mx) + wetR * mx) * outG;

        if (clipperOn)
        {
            procL = AnalogDSP::softClipOutput (procL);
            procR = AnalogDSP::softClipOutput (procR);
        }

        if (scListenOn && ! bypassed)
        {
            osL[i] = scListenL;
            osR[i] = scListenR;
        }
        else
        {
            osL[i] = dryL * (1.0 - act) + procL * act;
            osR[i] = dryR * (1.0 - act) + procR * act;
        }
    }

    os.processSamplesDown (baseBlock);

    float* outL = mainInOut.getWritePointer (0);
    float* outR = (numChannels > 1) ? mainInOut.getWritePointer (1) : nullptr;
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

    currentGrLDb.store (bypassed ? 0.0f : static_cast<float> (blockMinGrLDb), std::memory_order_relaxed);
    currentGrRDb.store (bypassed ? 0.0f : static_cast<float> (blockMinGrRDb), std::memory_order_relaxed);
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
