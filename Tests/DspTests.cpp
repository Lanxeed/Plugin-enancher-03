#include "PluginProcessor.h"

#include <chrono>
#include <cmath>
#include <iostream>
#include <vector>

namespace
{
int gFails = 0;

void expect(bool cond, const char* msg)
{
    if (! cond)
    {
        std::cerr << "FAIL: " << msg << std::endl;
        ++gFails;
    }
    else
    {
        std::cout << "PASS: " << msg << std::endl;
    }
}

bool bufferFinite(const juce::AudioBuffer<float>& b)
{
    for (int c = 0; c < b.getNumChannels(); ++c)
        for (int i = 0; i < b.getNumSamples(); ++i)
            if (! std::isfinite(b.getSample(c, i)))
                return false;
    return true;
}

float bufferRms(const juce::AudioBuffer<float>& b)
{
    double s = 0.0;
    int n = 0;
    for (int c = 0; c < b.getNumChannels(); ++c)
        for (int i = 0; i < b.getNumSamples(); ++i)
        {
            const float x = b.getSample(c, i);
            s += static_cast<double>(x * x);
            ++n;
        }
    return n > 0 ? static_cast<float>(std::sqrt(s / static_cast<double>(n))) : 0.0f;
}

void fillSine(juce::AudioBuffer<float>& b, double sr, float hz, float amp)
{
    for (int i = 0; i < b.getNumSamples(); ++i)
    {
        const float s = amp * std::sin(2.0f * 3.14159265f * hz * static_cast<float>(i) / static_cast<float>(sr));
        for (int c = 0; c < b.getNumChannels(); ++c)
            b.setSample(c, i, s);
    }
}

void setParam(DistraxProcessor& p, const char* id, float value)
{
    if (auto* param = p.getAPVTS().getParameter(id))
        param->setValueNotifyingHost(param->convertTo0to1(value));
}

void setBool(DistraxProcessor& p, const char* id, bool on)
{
    if (auto* param = p.getAPVTS().getParameter(id))
        param->setValueNotifyingHost(on ? 1.0f : 0.0f);
}

void setChoice(DistraxProcessor& p, const char* id, int index)
{
    if (auto* param = p.getAPVTS().getParameter(id))
        param->setValueNotifyingHost(param->convertTo0to1(static_cast<float>(index)));
}

void bypassAll(DistraxProcessor& p)
{
    setBool(p, "inputOn", false);
    setBool(p, "deNoiseOn", false);
    setBool(p, "deReverbOn", false);
    setBool(p, "transientOn", false);
    setBool(p, "enhanceOn", false);
    setBool(p, "stereoOn", false);
    setParam(p, "inputGain", 0.0f);
    setParam(p, "outputGain", 0.0f);
    setParam(p, "globalMix", 1.0f);
    setChoice(p, "channelMode", 2);
}
}

int main()
{
    juce::ScopedJuceInitialiser_GUI juceInit;

    DistraxProcessor proc;
    proc.setPlayConfigDetails(2, 2, 48000.0, 512);
    proc.prepareToPlay(48000.0, 512);

    expect(proc.getLatencySamples() == 0, "reports zero latency");
    expect(proc.getName() == "DISTRAX 03", "plugin name");

    juce::MidiBuffer midi;
    juce::AudioBuffer<float> buf(2, 512);

    buf.clear();
    proc.processBlock(buf, midi);
    expect(bufferFinite(buf), "silence produces finite output");
    expect(bufferRms(buf) < 1.0e-6f, "silence-in/silence-out");

    bypassAll(proc);
    fillSine(buf, 48000.0, 440.0f, 0.2f);
    juce::AudioBuffer<float> dry;
    dry.makeCopyOf(buf);
    proc.processBlock(buf, midi);
    expect(bufferFinite(buf), "bypass output finite");
    float maxDiff = 0.0f;
    for (int c = 0; c < 2; ++c)
        for (int i = 0; i < buf.getNumSamples(); ++i)
            maxDiff = std::max(maxDiff, std::abs(buf.getSample(c, i) - dry.getSample(c, i)));
    expect(maxDiff < 1.0e-4f, "bypass is transparent");

    for (int profile = 0; profile < 8; ++profile)
    {
        setChoice(proc, "profile", profile);
        proc.applyProfileRecommendations(profile);
        setBool(proc, "inputOn", true);
        setBool(proc, "deNoiseOn", true);
        setBool(proc, "deReverbOn", true);
        setBool(proc, "transientOn", true);
        setBool(proc, "enhanceOn", true);
        setBool(proc, "stereoOn", true);
        fillSine(buf, 48000.0, 220.0f + 40.0f * static_cast<float>(profile), 0.25f);
        proc.processBlock(buf, midi);
        expect(bufferFinite(buf), "profile processing finite");
        expect(bufferRms(buf) > 1.0e-5f, "profile processing produces audio");
    }

    setChoice(proc, "soundMode", 0);
    fillSine(buf, 48000.0, 330.0f, 0.3f);
    proc.processBlock(buf, midi);
    expect(bufferFinite(buf), "PURE mode finite");

    setChoice(proc, "soundMode", 1);
    fillSine(buf, 48000.0, 330.0f, 0.3f);
    proc.processBlock(buf, midi);
    expect(bufferFinite(buf), "HEAT mode finite");

    proc.setPlayConfigDetails(1, 1, 48000.0, 256);
    proc.prepareToPlay(48000.0, 256);
    juce::AudioBuffer<float> mono(1, 256);
    fillSine(mono, 48000.0, 180.0f, 0.2f);
    proc.processBlock(mono, midi);
    expect(bufferFinite(mono), "mono processing finite");

    proc.setPlayConfigDetails(2, 2, 48000.0, 512);
    proc.prepareToPlay(48000.0, 512);
    proc.startAnalyze();
    expect(proc.getEngine().isAnalyzing(), "analyze starts");
    bool analyzeFinite = true;
    const int blocks = static_cast<int>(std::ceil(2.5 * 48000.0 / 512.0)) + 2;
    for (int i = 0; i < blocks; ++i)
    {
        fillSine(buf, 48000.0, 1000.0f, 0.05f + 0.01f * static_cast<float>(i % 7));
        proc.processBlock(buf, midi);
        analyzeFinite = analyzeFinite && bufferFinite(buf);
    }
    expect(analyzeFinite, "analyze audio finite");
    expect(! proc.getEngine().isAnalyzing(), "analyze completes after ~2.5s");

    bypassAll(proc);
    const int cpuBlocks = 400;
    const auto t0 = std::chrono::steady_clock::now();
    for (int i = 0; i < cpuBlocks; ++i)
    {
        fillSine(buf, 48000.0, 440.0f, 0.2f);
        setBool(proc, "deNoiseOn", true);
        setBool(proc, "deReverbOn", true);
        setBool(proc, "transientOn", true);
        setBool(proc, "enhanceOn", true);
        setBool(proc, "stereoOn", true);
        setBool(proc, "inputOn", true);
        proc.processBlock(buf, midi);
    }
    const auto t1 = std::chrono::steady_clock::now();
    const double elapsed = std::chrono::duration<double>(t1 - t0).count();
    const double audioSec = static_cast<double>(cpuBlocks * 512) / 48000.0;
    const double load = elapsed / audioSec;
    std::cout << "CPU load estimate: " << (load * 100.0) << "% of realtime for one instance" << std::endl;
    expect(load < 0.35, "CPU comfortably below realtime");
    expect(bufferFinite(buf), "CPU test output finite");

    juce::AudioBuffer<float> hot(2, 512);
    fillSine(hot, 48000.0, 80.0f, 0.95f);
    proc.processBlock(hot, midi);
    expect(bufferFinite(hot), "hot signal stays finite");
    float peak = 0.0f;
    for (int c = 0; c < 2; ++c)
        peak = std::max(peak, hot.getMagnitude(c, 0, hot.getNumSamples()));
    expect(peak <= 1.05f, "soft clip keeps peaks bounded");

    setChoice(proc, "soundMode", 1);
    setBool(proc, "enhanceOn", true);
    setParam(proc, "drive", 0.8f);
    double dcAcc = 0.0;
    int dcN = 0;
    for (int n = 0; n < 24; ++n)
    {
        fillSine(buf, 48000.0, 220.0f, 0.35f);
        proc.processBlock(buf, midi);
        for (int i = 0; i < buf.getNumSamples(); ++i)
        {
            dcAcc += buf.getSample(0, i);
            ++dcN;
        }
    }
    const float dc = static_cast<float>(std::abs(dcAcc / std::max(dcN, 1)));
    expect(bufferFinite(buf), "HEAT DC test finite");
    expect(dc < 0.02f, "HEAT saturation does not leave large DC offset");

    setBool(proc, "deNoiseListen", true);
    fillSine(buf, 48000.0, 1000.0f, 0.2f);
    proc.processBlock(buf, midi);
    expect(bufferFinite(buf), "listen/solo path finite");
    setBool(proc, "deNoiseListen", false);

    auto& presets = proc.getPresetManager();
    expect(! presets.saveUserPreset("../evil"), "rejects path-like preset names");
    expect(presets.saveUserPreset("AuditPreset"), "saves user preset");
    setParam(proc, "outputGain", -6.0f);
    expect(presets.loadPreset("AuditPreset"), "loads user preset");
    expect(std::abs(proc.getAPVTS().getRawParameterValue("outputGain")->load()) < 0.05f, "preset restores output gain");
    expect(presets.deleteUserPreset("AuditPreset"), "deletes user preset");

    proc.startAnalyze();
    buf.clear();
    for (int i = 0; i < blocks; ++i)
        proc.processBlock(buf, midi);
    expect(! proc.getEngine().isAnalyzing(), "analyze on silence completes");

    if (gFails == 0)
        std::cout << "All DISTRAX 03 DSP tests passed." << std::endl;
    else
        std::cerr << gFails << " test(s) failed." << std::endl;

    return gFails == 0 ? 0 : 1;
}
