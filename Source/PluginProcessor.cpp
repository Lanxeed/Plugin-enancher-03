#include "PluginProcessor.h"
#include "PluginEditor.h"

DistraxProcessor::DistraxProcessor()
    : AudioProcessor(BusesProperties()
                         .withInput("Input", juce::AudioChannelSet::stereo(), true)
                         .withOutput("Output", juce::AudioChannelSet::stereo(), true)),
      apvts(*this, nullptr, "DISTRAX03", createParameterLayout()),
      presets(apvts)
{
    startTimerHz(30);
}

DistraxProcessor::~DistraxProcessor()
{
    stopTimer();
}

juce::AudioProcessorValueTreeState::ParameterLayout DistraxProcessor::createParameterLayout()
{
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> params;

    params.push_back(std::make_unique<juce::AudioParameterChoice>(
        juce::ParameterID { "profile", 1 }, "Profile",
        juce::StringArray { "VOICE", "PIANO", "DRUMS", "GUITAR", "BASS", "KEYBOARDS", "HAMMOND", "OTHER" }, 0));
    params.push_back(std::make_unique<juce::AudioParameterChoice>(
        juce::ParameterID { "soundMode", 1 }, "Sound Mode",
        juce::StringArray { "PURE", "HEAT" }, 0));
    params.push_back(std::make_unique<juce::AudioParameterChoice>(
        juce::ParameterID { "channelMode", 1 }, "Channel Mode",
        juce::StringArray { "AUTO", "MONO", "STEREO" }, 0));

    auto addBool = [&params](const char* id, const char* name, bool def)
    {
        params.push_back(std::make_unique<juce::AudioParameterBool>(juce::ParameterID { id, 1 }, name, def));
    };
    auto addFloat = [&params](const char* id, const char* name, float minV, float maxV, float def, float step = 0.0f)
    {
        juce::NormalisableRange<float> range(minV, maxV, step);
        params.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID { id, 1 }, name, range, def));
    };

    addBool("inputOn", "Input On", true);
    addFloat("inputGain", "Input Gain", -24.0f, 24.0f, 0.0f, 0.01f);
    addFloat("hpfHz", "HPF", 20.0f, 250.0f, 80.0f, 0.1f);
    addBool("inputListen", "Input Listen", false);

    addBool("deNoiseOn", "De-Noise On", true);
    addFloat("deNoiseAmount", "De-Noise", 0.0f, 1.0f, 0.42f, 0.001f);
    addFloat("deNoiseMix", "De-Noise Mix", 0.0f, 1.0f, 1.0f, 0.001f);
    addFloat("deNoiseRelease", "De-Noise Release", 0.02f, 0.60f, 0.12f, 0.001f);
    addFloat("deNoiseFloor", "De-Noise Floor", -90.0f, -24.0f, -58.0f, 0.1f);
    addBool("deNoiseListen", "De-Noise Listen", false);

    addBool("deReverbOn", "De-Reverb On", true);
    addFloat("deReverbAmount", "De-Reverb", 0.0f, 1.0f, 0.38f, 0.001f);
    addFloat("deReverbMix", "De-Reverb Mix", 0.0f, 1.0f, 1.0f, 0.001f);
    addFloat("deReverbRelease", "De-Reverb Release", 0.08f, 1.20f, 0.28f, 0.001f);
    addBool("deReverbListen", "De-Reverb Listen", false);

    addBool("transientOn", "Transient On", true);
    addFloat("transientAmount", "Transients", 0.0f, 1.0f, 0.36f, 0.001f);
    addFloat("transientMix", "Transient Mix", 0.0f, 1.0f, 1.0f, 0.001f);
    addBool("transientListen", "Transient Listen", false);

    addBool("enhanceOn", "Enhance On", true);
    addFloat("enhanceAmount", "Enhance", 0.0f, 1.0f, 0.40f, 0.001f);
    addFloat("enhanceMix", "Enhance Mix", 0.0f, 1.0f, 1.0f, 0.001f);
    addFloat("drive", "Drive", 0.0f, 1.0f, 0.18f, 0.001f);
    addFloat("lowEnd", "Low End", 0.0f, 1.0f, 0.45f, 0.001f);
    addBool("deEssOn", "De-Ess", true);
    addFloat("deEssThreshold", "De-Ess Threshold", 0.0f, 1.0f, 0.55f, 0.001f);
    addBool("enhanceListen", "Enhance Listen", false);

    addBool("stereoOn", "Stereo On", true);
    addFloat("stereoWidth", "Stereo Width", 0.0f, 1.0f, 0.50f, 0.001f);
    addFloat("stereoMix", "Stereo Mix", 0.0f, 1.0f, 1.0f, 0.001f);
    addFloat("phaseFix", "Phase Fix", 0.0f, 1.0f, 0.55f, 0.001f);
    addFloat("monoMakerHz", "Mono Maker", 40.0f, 400.0f, 120.0f, 0.1f);
    addBool("stereoListen", "Stereo Listen", false);

    addFloat("outputGain", "Output Gain", -24.0f, 24.0f, 0.0f, 0.01f);
    addFloat("globalMix", "Global Mix", 0.0f, 1.0f, 1.0f, 0.001f);

    return { params.begin(), params.end() };
}

void DistraxProcessor::prepareToPlay(double sampleRate, int samplesPerBlock)
{
    engine.prepare(sampleRate, samplesPerBlock, getTotalNumOutputChannels());
    setLatencySamples(engine.getLatencySamples());
}

void DistraxProcessor::releaseResources()
{
    engine.reset();
}

bool DistraxProcessor::isBusesLayoutSupported(const BusesLayout& layouts) const
{
    const auto& in = layouts.getMainInputChannelSet();
    const auto& out = layouts.getMainOutputChannelSet();
    if (in != out)
        return false;
    return in == juce::AudioChannelSet::mono() || in == juce::AudioChannelSet::stereo();
}

float DistraxProcessor::raw(const char* id) const
{
    if (auto* v = apvts.getRawParameterValue(id))
        return v->load();
    return 0.0f;
}

bool DistraxProcessor::rawBool(const char* id) const
{
    return raw(id) >= 0.5f;
}

distrax::EngineParams DistraxProcessor::captureParams() const
{
    distrax::EngineParams p;
    p.profile = static_cast<int>(raw("profile"));
    p.soundMode = static_cast<int>(raw("soundMode"));
    p.channelMode = static_cast<int>(raw("channelMode"));
    p.inputOn = rawBool("inputOn");
    p.inputGainDb = raw("inputGain");
    p.hpfHz = raw("hpfHz");
    p.deNoiseOn = rawBool("deNoiseOn");
    p.deNoiseAmount = raw("deNoiseAmount");
    p.deNoiseMix = raw("deNoiseMix");
    p.deNoiseRelease = raw("deNoiseRelease");
    p.deNoiseFloorDb = raw("deNoiseFloor");
    p.deReverbOn = rawBool("deReverbOn");
    p.deReverbAmount = raw("deReverbAmount");
    p.deReverbMix = raw("deReverbMix");
    p.deReverbRelease = raw("deReverbRelease");
    p.transientOn = rawBool("transientOn");
    p.transientAmount = raw("transientAmount");
    p.transientMix = raw("transientMix");
    p.enhanceOn = rawBool("enhanceOn");
    p.enhanceAmount = raw("enhanceAmount");
    p.enhanceMix = raw("enhanceMix");
    p.drive = raw("drive");
    p.lowEnd = raw("lowEnd");
    p.deEssOn = rawBool("deEssOn");
    p.deEssThreshold = raw("deEssThreshold");
    p.stereoOn = rawBool("stereoOn");
    p.stereoWidth = raw("stereoWidth");
    p.stereoMix = raw("stereoMix");
    p.phaseFix = raw("phaseFix");
    p.monoMakerHz = raw("monoMakerHz");
    p.outputGainDb = raw("outputGain");
    p.globalMix = raw("globalMix");

    p.listen = 0;
    if (rawBool("inputListen")) p.listen = 1;
    else if (rawBool("deNoiseListen")) p.listen = 2;
    else if (rawBool("deReverbListen")) p.listen = 3;
    else if (rawBool("transientListen")) p.listen = 4;
    else if (rawBool("enhanceListen")) p.listen = 5;
    else if (rawBool("stereoListen")) p.listen = 6;
    return p;
}

void DistraxProcessor::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ignoreUnused(midi);
    juce::ScopedNoDenormals noDenormals;

    const int numCh = buffer.getNumChannels();
    const int numSm = buffer.getNumSamples();
    if (numCh <= 0 || numSm <= 0)
        return;

    for (int ch = getTotalNumInputChannels(); ch < getTotalNumOutputChannels(); ++ch)
        buffer.clear(ch, 0, numSm);

    engine.setParameters(captureParams());

    float* ptrs[2] = { nullptr, nullptr };
    ptrs[0] = buffer.getWritePointer(0);
    if (numCh > 1)
        ptrs[1] = buffer.getWritePointer(1);

    engine.process(ptrs, numCh, numSm);
}

void DistraxProcessor::startAnalyze()
{
    engine.startAnalyze();
}

void DistraxProcessor::applyProfileRecommendations(int profileIndex)
{
    const auto& spec = distrax::profileSpec(profileIndex);
    auto setF = [this](const char* id, float value)
    {
        if (auto* p = apvts.getParameter(id))
            p->setValueNotifyingHost(p->convertTo0to1(value));
    };

    setF("hpfHz", spec.hpfHz);
    setF("deNoiseAmount", spec.recDeNoise);
    setF("deReverbAmount", spec.recDeReverb);
    setF("transientAmount", spec.recTransient);
    setF("enhanceAmount", spec.recEnhance);
    setF("stereoWidth", spec.recStereo);
    setF("lowEnd", spec.recLowEnd);
    setF("drive", spec.recDrive);
    setF("deEssThreshold", spec.recDeEss);
    if (auto* deess = apvts.getParameter("deEssOn"))
        deess->setValueNotifyingHost(profileIndex == 0 ? 1.0f : 0.0f);
}

void DistraxProcessor::setExclusiveListen(const juce::String& listenParamId)
{
    const char* ids[] = { "inputListen", "deNoiseListen", "deReverbListen", "transientListen", "enhanceListen", "stereoListen" };
    const bool currentlyOn = rawBool(listenParamId.toRawUTF8());
    for (auto* id : ids)
    {
        if (auto* p = apvts.getParameter(id))
        {
            const bool on = (! currentlyOn) && listenParamId == id;
            p->setValueNotifyingHost(on ? 1.0f : 0.0f);
        }
    }
}

void DistraxProcessor::applyAnalyzeResult(const distrax::AnalyzeResult& result)
{
    auto setF = [this](const char* id, float value)
    {
        if (auto* p = apvts.getParameter(id))
            p->setValueNotifyingHost(p->convertTo0to1(value));
    };

    setF("inputGain", result.inputGainDb);
    setF("deNoiseAmount", result.deNoiseAmount);
    setF("deNoiseFloor", result.deNoiseFloorDb);
    setF("deReverbAmount", result.deReverbAmount);
    setF("transientAmount", result.transientAmount);
    setF("enhanceAmount", result.enhanceAmount);
}

void DistraxProcessor::timerCallback()
{
    distrax::AnalyzeResult result;
    if (engine.consumeAnalyzeResult(result))
        applyAnalyzeResult(result);
}

void DistraxProcessor::getStateInformation(juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    state.setProperty("presetName", presets.getCurrentPresetName(), nullptr);
    if (auto xml = state.createXml())
        copyXmlToBinary(*xml, destData);
}

void DistraxProcessor::setStateInformation(const void* data, int sizeInBytes)
{
    if (auto xml = getXmlFromBinary(data, sizeInBytes))
        if (xml->hasTagName(apvts.state.getType()))
            apvts.replaceState(juce::ValueTree::fromXml(*xml));
}

juce::AudioProcessorEditor* DistraxProcessor::createEditor()
{
    return new DistraxEditor(*this);
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new DistraxProcessor();
}
