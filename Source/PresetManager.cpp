#include "PresetManager.h"
#include "Profiles.h"

PresetManager::PresetManager(juce::AudioProcessorValueTreeState& state)
    : apvts(state)
{
}

juce::File PresetManager::getPresetDirectory() const
{
    auto dir = juce::File::getSpecialLocation(juce::File::userApplicationDataDirectory)
                   .getChildFile("Lorenzo Innocente")
                   .getChildFile("DISTRAX 03")
                   .getChildFile("Presets");
    dir.createDirectory();
    return dir;
}

juce::StringArray PresetManager::getFactoryPresetNames() const
{
    return { "Init", "LUNA Voice", "LUNA Bass", "LUNA Drums", "LUNA Other" };
}

juce::StringArray PresetManager::getUserPresetNames() const
{
    juce::StringArray names;
    for (const auto& entry : juce::RangedDirectoryIterator(getPresetDirectory(), false, "*.distrax", juce::File::findFiles))
        names.add(entry.getFile().getFileNameWithoutExtension());
    names.sort(true);
    return names;
}

bool PresetManager::isFactoryPreset(const juce::String& name) const
{
    return getFactoryPresetNames().contains(name);
}

void PresetManager::setFloat(const juce::String& id, float value)
{
    if (auto* p = apvts.getParameter(id))
        p->setValueNotifyingHost(p->convertTo0to1(value));
}

void PresetManager::setBool(const juce::String& id, bool value)
{
    if (auto* p = apvts.getParameter(id))
        p->setValueNotifyingHost(value ? 1.0f : 0.0f);
}

void PresetManager::setChoice(const juce::String& id, int index)
{
    if (auto* p = dynamic_cast<juce::AudioParameterChoice*>(apvts.getParameter(id)))
        p->setValueNotifyingHost(p->convertTo0to1(static_cast<float>(index)));
}

void PresetManager::applyFactoryPreset(const juce::String& name)
{
    int profile = 0;
    if (name == "LUNA Voice") profile = 0;
    else if (name == "LUNA Bass") profile = 4;
    else if (name == "LUNA Drums") profile = 2;
    else if (name == "LUNA Other") profile = 7;

    const auto& spec = distrax::profileSpec(profile);
    setChoice("profile", profile);
    setChoice("soundMode", name == "LUNA Bass" || name == "LUNA Drums" ? 1 : 0);
    setChoice("channelMode", 0);
    setBool("inputOn", true);
    setFloat("inputGain", spec.recInputDb);
    setFloat("hpfHz", spec.hpfHz);
    setBool("deNoiseOn", true);
    setFloat("deNoiseAmount", spec.recDeNoise);
    setFloat("deNoiseMix", 1.0f);
    setFloat("deNoiseRelease", 0.12f);
    setFloat("deNoiseFloor", -58.0f);
    setBool("deReverbOn", true);
    setFloat("deReverbAmount", spec.recDeReverb);
    setFloat("deReverbMix", 1.0f);
    setFloat("deReverbRelease", 0.28f);
    setBool("transientOn", true);
    setFloat("transientAmount", spec.recTransient);
    setFloat("transientMix", 1.0f);
    setBool("enhanceOn", true);
    setFloat("enhanceAmount", spec.recEnhance);
    setFloat("enhanceMix", 1.0f);
    setFloat("drive", spec.recDrive);
    setFloat("lowEnd", spec.recLowEnd);
    setBool("deEssOn", profile == 0);
    setFloat("deEssThreshold", spec.recDeEss);
    setBool("stereoOn", true);
    setFloat("stereoWidth", spec.recStereo);
    setFloat("stereoMix", 1.0f);
    setFloat("phaseFix", 0.55f);
    setFloat("monoMakerHz", profile == 4 ? 90.0f : 120.0f);
    setFloat("outputGain", 0.0f);
    setFloat("globalMix", 1.0f);
}

namespace
{
juce::String sanitizePresetName(const juce::String& name)
{
    const auto trimmed = name.trim();
    if (trimmed.isEmpty() || trimmed == "." || trimmed.contains(".."))
        return {};
    if (trimmed.containsAnyOf("\\/:*?\"<>|"))
        return {};
    return trimmed;
}
}

bool PresetManager::saveUserPreset(const juce::String& name)
{
    const auto trimmed = sanitizePresetName(name);
    if (trimmed.isEmpty() || isFactoryPreset(trimmed))
        return false;

    auto xml = apvts.copyState().createXml();
    if (xml == nullptr)
        return false;

    const auto file = getPresetDirectory().getChildFile(trimmed + ".distrax");
    if (! xml->writeTo(file))
        return false;

    currentName = trimmed;
    return true;
}

bool PresetManager::loadPreset(const juce::String& name)
{
    if (isFactoryPreset(name))
    {
        applyFactoryPreset(name);
        currentName = name;
        return true;
    }

    const auto safe = sanitizePresetName(name);
    if (safe.isEmpty())
        return false;

    const auto file = getPresetDirectory().getChildFile(safe + ".distrax");
    if (! file.existsAsFile())
        return false;

    auto xml = juce::XmlDocument::parse(file);
    if (xml == nullptr || ! xml->hasTagName(apvts.state.getType()))
        return false;

    apvts.replaceState(juce::ValueTree::fromXml(*xml));
    currentName = name;
    return true;
}

bool PresetManager::deleteUserPreset(const juce::String& name)
{
    if (isFactoryPreset(name))
        return false;

    const auto safe = sanitizePresetName(name);
    if (safe.isEmpty())
        return false;

    const auto file = getPresetDirectory().getChildFile(safe + ".distrax");
    if (! file.existsAsFile())
        return false;

    const bool ok = file.deleteFile();
    if (ok && currentName == name)
        currentName = "Init";
    return ok;
}
