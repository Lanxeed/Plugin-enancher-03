#pragma once

#include "DistraxEngine.h"
#include "PresetManager.h"

#include <juce_audio_processors/juce_audio_processors.h>

class DistraxProcessor : public juce::AudioProcessor,
                         private juce::Timer
{
public:
    DistraxProcessor();
    ~DistraxProcessor() override;

    void prepareToPlay(double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;
    bool isBusesLayoutSupported(const BusesLayout& layouts) const override;
    using juce::AudioProcessor::processBlock;
    void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "DISTRAX 03"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram(int) override {}
    const juce::String getProgramName(int) override { return "Default"; }
    void changeProgramName(int, const juce::String&) override {}

    void getStateInformation(juce::MemoryBlock& destData) override;
    void setStateInformation(const void* data, int sizeInBytes) override;

    juce::AudioProcessorValueTreeState& getAPVTS() noexcept { return apvts; }
    PresetManager& getPresetManager() noexcept { return presets; }
    distrax::DistraxEngine& getEngine() noexcept { return engine; }

    void startAnalyze();
    void applyProfileRecommendations(int profileIndex);
    void setExclusiveListen(const juce::String& listenParamId);
    distrax::EngineParams captureParams() const;

    static juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();

private:
    void timerCallback() override;
    void applyAnalyzeResult(const distrax::AnalyzeResult& result);
    float raw(const char* id) const;
    bool rawBool(const char* id) const;

    juce::AudioProcessorValueTreeState apvts;
    PresetManager presets;
    distrax::DistraxEngine engine;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(DistraxProcessor)
};
