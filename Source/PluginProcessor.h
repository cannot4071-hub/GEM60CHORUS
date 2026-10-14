#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include "ChorusDSP.h"

// Output LEVEL default.  Used for the parameter default AND for double-click-to-reset on the LEVEL fader.
inline constexpr float kOutputDefaultDb = 0.0f;

class BBD60Processor : public juce::AudioProcessor
{
public:
    BBD60Processor();
    ~BBD60Processor() override = default;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout&) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "GEM 60 CHORUS"; }
    bool acceptsMidi() const override  { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.05; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;

    juce::AudioProcessorValueTreeState apvts;

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();
    bbd60::ChorusEngine engine;

    std::atomic<float>* pOn = nullptr;   std::atomic<float>* pType = nullptr;
    std::atomic<float>* pMix = nullptr;  std::atomic<float>* pNoise = nullptr;
    std::atomic<float>* pOut = nullptr;  std::atomic<float>* pMono = nullptr;
    std::atomic<float>* pSpeed = nullptr; std::atomic<float>* pSpeedOn = nullptr;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (BBD60Processor)
};
