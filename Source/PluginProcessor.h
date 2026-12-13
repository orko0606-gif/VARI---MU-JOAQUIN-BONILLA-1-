#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_dsp/juce_dsp.h>
#include "AnalogDSP.h"
#include "PresetManager.h"
#include <atomic>
#include <array>
#include <memory>

class VariMu670AudioProcessor : public juce::AudioProcessor
{
public:
    VariMu670AudioProcessor();
    ~VariMu670AudioProcessor() override;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;

   #ifndef JucePlugin_PreferredChannelConfigurations
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
   #endif

    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override;

    const juce::String getName() const override;

    bool acceptsMidi() const override;
    bool producesMidi() const override;
    bool isMidiEffect() const override;
    double getTailLengthSeconds() const override;

    int getNumPrograms() override;
    int getCurrentProgram() override;
    void setCurrentProgram (int index) override;
    const juce::String getProgramName (int index) override;
    void changeProgramName (int index, const juce::String& newName) override;

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    juce::AudioProcessorParameter* getBypassParameter() const override;

    juce::AudioProcessorValueTreeState apvts;
    PresetManager presetManager;
    static juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();

    float getGainReductionLeftDb()  const noexcept { return currentGrLDb.load (std::memory_order_relaxed); }
    float getGainReductionRightDb() const noexcept { return currentGrRDb.load (std::memory_order_relaxed); }
    float getInputLevelDb()         const noexcept { return currentInDb.load  (std::memory_order_relaxed); }
    float getOutputLevelDb()        const noexcept { return currentOutDb.load (std::memory_order_relaxed); }
    bool  isBypassedNow()           const noexcept { return currentBypassed.load (std::memory_order_relaxed); }

private:
    void reconfigureAnalogRate (double osRate, int modelIdx);

    double baseSampleRate = 44100.0;
    int    maxBlockSize   = 512;
    int    activeOsIndex  = -1; // 0=2x, 1=4x, 2=8x, 3=16x
    int    lastModelIdx   = -1;
    double lastScFreq     = -1.0;
    double lastAirDb      = -999.0;

    std::array<std::unique_ptr<juce::dsp::Oversampling<double>>, 4> oversamplers;
    juce::AudioBuffer<double> doubleBuffer;
    juce::AudioBuffer<double> scDoubleBuffer;

    AnalogDSP::TransformerCore inTrafoL, inTrafoR;
    AnalogDSP::TransformerCore outTrafoL, outTrafoR;
    AnalogDSP::VariMuTubeCell  tubeCellA, tubeCellB;
    AnalogDSP::ProgramDependentDetector detectorA, detectorB;
    AnalogDSP::AnalogFloorGenerator floorL, floorR;
    AnalogDSP::Biquad64 scHpfA, scHpfB;
    AnalogDSP::Biquad64 airShelfL, airShelfR;

    double fbA = 0.0, fbB = 0.0;
    double autoGainDbSmooth = 0.0;
    double autoGainCoeff    = 0.9999;

    juce::SmoothedValue<double> inputGainSmooth;
    juce::SmoothedValue<double> outputGainSmooth;
    juce::SmoothedValue<double> warmthSmooth;
    juce::SmoothedValue<double> ironSmooth;
    juce::SmoothedValue<double> mixSmooth;
    juce::SmoothedValue<double> threshSmooth;
    juce::SmoothedValue<double> biasSmooth;
    juce::SmoothedValue<double> headroomDriveSmooth;
    juce::SmoothedValue<double> activeSmooth;

    std::atomic<float> currentGrLDb    { 0.0f };
    std::atomic<float> currentGrRDb    { 0.0f };
    std::atomic<float> currentInDb     { -60.0f };
    std::atomic<float> currentOutDb    { -60.0f };
    std::atomic<bool>  currentBypassed { false };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (VariMu670AudioProcessor)
};
