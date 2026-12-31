#pragma once

#include <juce_audio_processors/juce_audio_processors.h>

class PresetManager
{
public:
    explicit PresetManager(juce::AudioProcessorValueTreeState& state);

    juce::File getPresetDirectory() const;
    juce::StringArray getUserPresetNames() const;
    juce::StringArray getFactoryPresetNames() const;

    bool saveUserPreset(const juce::String& name);
    bool loadPreset(const juce::String& name);
    bool deleteUserPreset(const juce::String& name);
    bool isFactoryPreset(const juce::String& name) const;

    juce::String getCurrentPresetName() const { return currentName; }

private:
    void applyFactoryPreset(const juce::String& name);
    void setFloat(const juce::String& id, float value);
    void setBool(const juce::String& id, bool value);
    void setChoice(const juce::String& id, int index);

    juce::AudioProcessorValueTreeState& apvts;
    juce::String currentName { "Init" };
};
