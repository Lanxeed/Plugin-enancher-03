#include "PluginEditor.h"

namespace
{
void setupLabel(juce::Label& l, const juce::String& text)
{
    l.setText(text, juce::dontSendNotification);
    l.setJustificationType(juce::Justification::centred);
    l.setColour(juce::Label::textColourId, DistraxLookAndFeel::silk());
    l.setFont(juce::Font(juce::FontOptions(11.0f, juce::Font::bold)));
}

void placeKnob(juce::Rectangle<int> slot, juce::Slider& knob, juce::Label& label)
{
    label.setBounds(slot.removeFromBottom(16));
    knob.setBounds(slot.reduced(4));
}
}

DistraxEditor::DistraxEditor(DistraxProcessor& p)
    : AudioProcessorEditor(&p), processor(p)
{
    setLookAndFeel(&lnf);
    setOpaque(true);

    constrainer.setSizeLimits(980, 560, 1760, 1180);
    setConstrainer(&constrainer);
    setResizable(true, true);
    setSize(1180, 640);

    auto addProfile = [this](int index)
    {
        const auto& spec = distrax::profileSpec(index);
        auto* b = profileButtons.add(new juce::TextButton(spec.name));
        b->setClickingTogglesState(true);
        b->setRadioGroupId(1001);
        b->setTooltip(juce::String(spec.name) + " / " + spec.italian);
        b->onClick = [this, index]
        {
            if (auto* param = processor.getAPVTS().getParameter("profile"))
                param->setValueNotifyingHost(param->convertTo0to1(static_cast<float>(index)));
            processor.applyProfileRecommendations(index);
        };
        addAndMakeVisible(b);
    };
    for (int i = 0; i < 8; ++i)
        addProfile(i);

    auto setupBtn = [this](juce::TextButton& b)
    {
        b.setClickingTogglesState(false);
        addAndMakeVisible(b);
    };
    setupBtn(saveBtn);
    setupBtn(loadBtn);
    setupBtn(deleteBtn);
    setupBtn(analyzeBtn);
    advancedBtn.setClickingTogglesState(true);
    addAndMakeVisible(advancedBtn);

    pureBtn.setClickingTogglesState(true);
    heatBtn.setClickingTogglesState(true);
    pureBtn.setRadioGroupId(1002);
    heatBtn.setRadioGroupId(1002);
    addAndMakeVisible(pureBtn);
    addAndMakeVisible(heatBtn);

    deEssBtn.setClickingTogglesState(true);
    addAndMakeVisible(deEssBtn);

    addAndMakeVisible(presetBox);
    presetBox.setTextWhenNothingSelected("Presets");
    refreshPresetBox();

    auto initKnob = [this](juce::Slider& s, juce::Label& l, const juce::String& name, bool big)
    {
        styleKnob(s, big);
        setupLabel(l, name);
        addAndMakeVisible(s);
        addAndMakeVisible(l);
    };

    initKnob(inputKnob, inputLbl, "INPUT", true);
    initKnob(deNoiseKnob, deNoiseLbl, "DE-NOISE", true);
    initKnob(deReverbKnob, deReverbLbl, "DE-REVERB", true);
    initKnob(transientKnob, transientLbl, "TRANSIENTS", true);
    initKnob(enhanceKnob, enhanceLbl, "ENHANCE", true);
    initKnob(stereoKnob, stereoLbl, "STEREO", true);
    initKnob(outputKnob, outputLbl, "OUTPUT", true);
    initKnob(mixKnob, mixLbl, "MIX", true);

    initKnob(deNoiseMix, deNoiseMixLbl, "DN MIX", false);
    initKnob(deReverbMix, deReverbMixLbl, "DR MIX", false);
    initKnob(transientMix, transientMixLbl, "TR MIX", false);
    initKnob(enhanceMix, enhanceMixLbl, "EN MIX", false);
    initKnob(stereoMix, stereoMixLbl, "ST MIX", false);
    initKnob(driveKnob, driveLbl, "DRIVE", false);
    initKnob(hpfKnob, hpfLbl, "HPF", false);
    initKnob(deEssKnob, deEssLbl, "DE-ESS", false);
    initKnob(dnReleaseKnob, dnReleaseLbl, "DN REL", false);
    initKnob(drReleaseKnob, drReleaseLbl, "DR REL", false);
    initKnob(lowEndKnob, lowEndLbl, "LOW END", false);
    initKnob(monoMakerKnob, monoMakerLbl, "MONO-MK", false);
    initKnob(phaseFixKnob, phaseFixLbl, "PHASE", false);
    initKnob(dnFloorKnob, dnFloorLbl, "DN FLOOR", false);

    auto initToggle = [this](juce::ToggleButton& b)
    {
        addAndMakeVisible(b);
    };
    initToggle(inputOn); initToggle(deNoiseOn); initToggle(deReverbOn);
    initToggle(transientOn); initToggle(enhanceOn); initToggle(stereoOn);
    initToggle(inputListen); initToggle(deNoiseListen); initToggle(deReverbListen);
    initToggle(transientListen); initToggle(enhanceListen); initToggle(stereoListen);

    attachKnob(inputKnob, "inputGain", inputAtt);
    attachKnob(deNoiseKnob, "deNoiseAmount", deNoiseAtt);
    attachKnob(deReverbKnob, "deReverbAmount", deReverbAtt);
    attachKnob(transientKnob, "transientAmount", transientAtt);
    attachKnob(enhanceKnob, "enhanceAmount", enhanceAtt);
    attachKnob(stereoKnob, "stereoWidth", stereoAtt);
    attachKnob(outputKnob, "outputGain", outputAtt);
    attachKnob(mixKnob, "globalMix", mixAtt);
    attachKnob(deNoiseMix, "deNoiseMix", deNoiseMixAtt);
    attachKnob(deReverbMix, "deReverbMix", deReverbMixAtt);
    attachKnob(transientMix, "transientMix", transientMixAtt);
    attachKnob(enhanceMix, "enhanceMix", enhanceMixAtt);
    attachKnob(stereoMix, "stereoMix", stereoMixAtt);
    attachKnob(driveKnob, "drive", driveAtt);
    attachKnob(hpfKnob, "hpfHz", hpfAtt);
    attachKnob(deEssKnob, "deEssThreshold", deEssAtt);
    attachKnob(dnReleaseKnob, "deNoiseRelease", dnReleaseAtt);
    attachKnob(drReleaseKnob, "deReverbRelease", drReleaseAtt);
    attachKnob(lowEndKnob, "lowEnd", lowEndAtt);
    attachKnob(monoMakerKnob, "monoMakerHz", monoMakerAtt);
    attachKnob(phaseFixKnob, "phaseFix", phaseFixAtt);
    attachKnob(dnFloorKnob, "deNoiseFloor", dnFloorAtt);

    attachButton(inputOn, "inputOn", inputOnAtt);
    attachButton(deNoiseOn, "deNoiseOn", deNoiseOnAtt);
    attachButton(deReverbOn, "deReverbOn", deReverbOnAtt);
    attachButton(transientOn, "transientOn", transientOnAtt);
    attachButton(enhanceOn, "enhanceOn", enhanceOnAtt);
    attachButton(stereoOn, "stereoOn", stereoOnAtt);

    auto bindListen = [this](juce::ToggleButton& b, const juce::String& id)
    {
        b.onClick = [this, &b, id]
        {
            processor.setExclusiveListen(id);
            juce::ignoreUnused(b);
        };
    };
    bindListen(inputListen, "inputListen");
    bindListen(deNoiseListen, "deNoiseListen");
    bindListen(deReverbListen, "deReverbListen");
    bindListen(transientListen, "transientListen");
    bindListen(enhanceListen, "enhanceListen");
    bindListen(stereoListen, "stereoListen");

    channelModeBox.addItem("AUTO", 1);
    channelModeBox.addItem("MONO", 2);
    channelModeBox.addItem("STEREO", 3);
    addAndMakeVisible(channelModeBox);
    channelAtt = std::make_unique<ComboAtt>(processor.getAPVTS(), "channelMode", channelModeBox);
    setupLabel(channelLbl, "CHANNEL");
    addAndMakeVisible(channelLbl);

    setupLabel(advTitle, "ADVANCED  ·  PER-STAGE MIX, DRIVE, FILTERS, PHASE");
    addAndMakeVisible(advTitle);

    addAndMakeVisible(meters);

    analyzeBtn.onClick = [this]
    {
        processor.startAnalyze();
    };

    advancedBtn.onClick = [this]
    {
        setAdvancedVisible(advancedBtn.getToggleState());
    };

    pureBtn.onClick = [this]
    {
        if (auto* param = processor.getAPVTS().getParameter("soundMode"))
            param->setValueNotifyingHost(param->convertTo0to1(0.0f));
    };
    heatBtn.onClick = [this]
    {
        if (auto* param = processor.getAPVTS().getParameter("soundMode"))
            param->setValueNotifyingHost(param->convertTo0to1(1.0f));
    };
    deEssBtn.onClick = [this]
    {
        if (auto* param = processor.getAPVTS().getParameter("deEssOn"))
            param->setValueNotifyingHost(deEssBtn.getToggleState() ? 1.0f : 0.0f);
    };

    saveBtn.onClick = [this]
    {
        auto* aw = new juce::AlertWindow("Save Preset", "Preset name:", juce::AlertWindow::NoIcon);
        aw->addTextEditor("name", processor.getPresetManager().getCurrentPresetName());
        aw->addButton("Save", 1, juce::KeyPress(juce::KeyPress::returnKey));
        aw->addButton("Cancel", 0, juce::KeyPress(juce::KeyPress::escapeKey));
        aw->enterModalState(true, juce::ModalCallbackFunction::create([this, aw](int result)
        {
            if (result == 1)
            {
                processor.getPresetManager().saveUserPreset(aw->getTextEditorContents("name"));
                refreshPresetBox();
            }
            delete aw;
        }), true);
    };
    loadBtn.onClick = [this]
    {
        processor.getPresetManager().loadPreset(presetBox.getText());
    };
    deleteBtn.onClick = [this]
    {
        processor.getPresetManager().deleteUserPreset(presetBox.getText());
        refreshPresetBox();
    };
    presetBox.onChange = [this]
    {
        if (presetBox.getSelectedId() > 0)
            processor.getPresetManager().loadPreset(presetBox.getText());
    };

    setAdvancedVisible(false);
    startTimerHz(30);
}

DistraxEditor::~DistraxEditor()
{
    stopTimer();
    setLookAndFeel(nullptr);
}

void DistraxEditor::styleKnob(juce::Slider& s, bool big)
{
    s.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
    s.setTextBoxStyle(juce::Slider::TextBoxBelow, false, big ? 64 : 56, 16);
    s.setRotaryParameters(juce::MathConstants<float>::pi * 1.2f,
                          juce::MathConstants<float>::pi * 2.8f, true);
    s.setPopupDisplayEnabled(true, true, this);
}

void DistraxEditor::attachKnob(juce::Slider& s, const juce::String& id, std::unique_ptr<SliderAtt>& att)
{
    att = std::make_unique<SliderAtt>(processor.getAPVTS(), id, s);
}

void DistraxEditor::attachButton(juce::ToggleButton& b, const juce::String& id, std::unique_ptr<ButtonAtt>& att)
{
    att = std::make_unique<ButtonAtt>(processor.getAPVTS(), id, b);
}

void DistraxEditor::refreshPresetBox()
{
    presetBox.clear(juce::dontSendNotification);
    int id = 1;
    presetBox.addSectionHeading("Factory");
    for (const auto& n : processor.getPresetManager().getFactoryPresetNames())
        presetBox.addItem(n, id++);
    presetBox.addSectionHeading("User");
    for (const auto& n : processor.getPresetManager().getUserPresetNames())
        presetBox.addItem(n, id++);
    presetBox.setText(processor.getPresetManager().getCurrentPresetName(), juce::dontSendNotification);
}

void DistraxEditor::setAdvancedVisible(bool shouldBeVisible)
{
    advanced = shouldBeVisible;
    advancedBtn.setToggleState(advanced, juce::dontSendNotification);

    juce::Component* adv[] = {
        &deNoiseMix, &deReverbMix, &transientMix, &enhanceMix, &stereoMix,
        &driveKnob, &hpfKnob, &deEssKnob, &dnReleaseKnob, &drReleaseKnob,
        &lowEndKnob, &monoMakerKnob, &phaseFixKnob, &dnFloorKnob,
        &deNoiseMixLbl, &deReverbMixLbl, &transientMixLbl, &enhanceMixLbl, &stereoMixLbl,
        &driveLbl, &hpfLbl, &deEssLbl, &dnReleaseLbl, &drReleaseLbl,
        &lowEndLbl, &monoMakerLbl, &phaseFixLbl, &dnFloorLbl,
        &channelModeBox, &channelLbl, &advTitle
    };
    for (auto* c : adv)
        c->setVisible(advanced);

    setSize(getWidth(), advanced ? 860 : 640);
    resized();
}

void DistraxEditor::paint(juce::Graphics& g)
{
    auto bounds = getLocalBounds().toFloat();
    g.fillAll(juce::Colour(0xff0b0b0b));

    auto ears = bounds;
    g.setColour(juce::Colour(0xff2a2a2a));
    g.fillRect(ears.removeFromLeft(18.0f));
    g.fillRect(bounds.removeFromRight(18.0f));

    auto screw = [&g](float x, float y)
    {
        g.setColour(juce::Colour(0xff8a8a8a));
        g.fillEllipse(x, y, 8.0f, 8.0f);
        g.setColour(juce::Colour(0xff2a2a2a));
        g.drawLine(x + 1.5f, y + 4.0f, x + 6.5f, y + 4.0f, 1.0f);
    };
    screw(5.0f, 10.0f);
    screw(5.0f, static_cast<float>(getHeight()) - 18.0f);
    screw(static_cast<float>(getWidth()) - 13.0f, 10.0f);
    screw(static_cast<float>(getWidth()) - 13.0f, static_cast<float>(getHeight()) - 18.0f);

    auto panel = getLocalBounds().reduced(22, 10).toFloat();
    juce::ColourGradient chassis(juce::Colour(0xff242424), panel.getX(), panel.getY(),
                                 juce::Colour(0xff141414), panel.getX(), panel.getBottom(), false);
    g.setGradientFill(chassis);
    g.fillRoundedRectangle(panel, 6.0f);

    g.setColour(juce::Colour(0x14ffffff));
    for (int y = 14; y < getHeight(); y += 3)
        g.drawHorizontalLine(y, 24.0f, static_cast<float>(getWidth() - 24));

    g.setColour(DistraxLookAndFeel::silk());
    g.setFont(juce::Font(juce::FontOptions(26.0f, juce::Font::bold)));
    g.drawText("DISTRAX 03", 36, 14, 220, 28, juce::Justification::centredLeft);
    g.setFont(juce::Font(juce::FontOptions(12.0f, juce::Font::plain)));
    g.setColour(DistraxLookAndFeel::amber());
    g.drawText("LORENZO INNOCENTE", 36, 40, 220, 16, juce::Justification::centredLeft);

    const bool analyzing = processor.getEngine().isAnalyzing();
    auto led = juce::Rectangle<float>(250.0f, 22.0f, 12.0f, 12.0f);
    g.setColour(analyzing ? DistraxLookAndFeel::amber() : DistraxLookAndFeel::ledOff());
    g.fillEllipse(led);
    if (analyzing)
    {
        g.setColour(DistraxLookAndFeel::amber().withAlpha(0.35f));
        g.fillEllipse(led.expanded(4.0f));
        g.setColour(DistraxLookAndFeel::silk());
        g.setFont(juce::Font(juce::FontOptions(11.0f, juce::Font::bold)));
        const int pct = juce::roundToInt(processor.getEngine().getAnalyzeProgress() * 100.0f);
        g.drawText("LEARN " + juce::String(pct) + "%", 268, 18, 90, 18, juce::Justification::centredLeft);
    }

    const float corr = processor.getEngine().getCorrelation();
    auto corrLed = juce::Rectangle<float>(static_cast<float>(getWidth()) - 168.0f, 22.0f, 12.0f, 12.0f);
    juce::Colour corrColour = DistraxLookAndFeel::ledGreen();
    if (corr < 0.0f)
        corrColour = DistraxLookAndFeel::ledRed();
    else if (corr < 0.35f)
        corrColour = DistraxLookAndFeel::amber();
    g.setColour(corrColour);
    g.fillEllipse(corrLed);
    g.setColour(DistraxLookAndFeel::silk());
    g.setFont(juce::Font(juce::FontOptions(11.0f, juce::Font::bold)));
    g.drawText("PHASE", static_cast<float>(getWidth()) - 152.0f, 18.0f, 50.0f, 18.0f, juce::Justification::centredLeft);

    if (processor.getEngine().isDetectedMono())
        g.drawText("MONO", static_cast<float>(getWidth()) - 100.0f, 18.0f, 50.0f, 18.0f, juce::Justification::centredLeft);
}

void DistraxEditor::resized()
{
    auto area = getLocalBounds().reduced(28, 12);
    auto top = area.removeFromTop(48);
    top.removeFromLeft(250);
    presetBox.setBounds(top.removeFromLeft(220).reduced(2, 10));
    saveBtn.setBounds(top.removeFromLeft(58).reduced(2, 10));
    loadBtn.setBounds(top.removeFromLeft(58).reduced(2, 10));
    deleteBtn.setBounds(top.removeFromLeft(52).reduced(2, 10));
    advancedBtn.setBounds(top.removeFromRight(100).reduced(2, 10));

    auto profiles = area.removeFromTop(36);
    const int pw = profiles.getWidth() / 8;
    for (int i = 0; i < profileButtons.size(); ++i)
        profileButtons[i]->setBounds(profiles.removeFromLeft(pw).reduced(3, 4));

    auto modes = area.removeFromTop(34);
    analyzeBtn.setBounds(modes.removeFromLeft(110).reduced(3, 3));
    pureBtn.setBounds(modes.removeFromLeft(70).reduced(3, 3));
    heatBtn.setBounds(modes.removeFromLeft(70).reduced(3, 3));
    deEssBtn.setBounds(modes.removeFromLeft(80).reduced(3, 3));

    auto meterArea = area.removeFromRight(150);
    meters.setBounds(meterArea.reduced(4));

    if (advanced)
    {
        auto adv = area.removeFromBottom(210);
        layoutAdvanced(adv);
    }

    layoutSimple(area);
}

void DistraxEditor::layoutSimple(juce::Rectangle<int> area)
{
    auto toggles = area.removeFromTop(28);
    const int tw = toggles.getWidth() / 6;
    auto placeT = [&](juce::ToggleButton& on, juce::ToggleButton& listen)
    {
        auto slot = toggles.removeFromLeft(tw).reduced(2, 2);
        on.setBounds(slot.removeFromLeft(slot.getWidth() / 2));
        listen.setBounds(slot);
    };
    placeT(inputOn, inputListen);
    placeT(deNoiseOn, deNoiseListen);
    placeT(deReverbOn, deReverbListen);
    placeT(transientOn, transientListen);
    placeT(enhanceOn, enhanceListen);
    placeT(stereoOn, stereoListen);

    const int kw = area.getWidth() / 8;
    placeKnob(area.removeFromLeft(kw), inputKnob, inputLbl);
    placeKnob(area.removeFromLeft(kw), deNoiseKnob, deNoiseLbl);
    placeKnob(area.removeFromLeft(kw), deReverbKnob, deReverbLbl);
    placeKnob(area.removeFromLeft(kw), transientKnob, transientLbl);
    placeKnob(area.removeFromLeft(kw), enhanceKnob, enhanceLbl);
    placeKnob(area.removeFromLeft(kw), stereoKnob, stereoLbl);
    placeKnob(area.removeFromLeft(kw), outputKnob, outputLbl);
    placeKnob(area, mixKnob, mixLbl);
}

void DistraxEditor::layoutAdvanced(juce::Rectangle<int> area)
{
    advTitle.setBounds(area.removeFromTop(18));
    auto row1 = area.removeFromTop(area.getHeight() / 2);
    auto row2 = area;
    const int w1 = row1.getWidth() / 7;
    placeKnob(row1.removeFromLeft(w1), deNoiseMix, deNoiseMixLbl);
    placeKnob(row1.removeFromLeft(w1), deReverbMix, deReverbMixLbl);
    placeKnob(row1.removeFromLeft(w1), transientMix, transientMixLbl);
    placeKnob(row1.removeFromLeft(w1), enhanceMix, enhanceMixLbl);
    placeKnob(row1.removeFromLeft(w1), stereoMix, stereoMixLbl);
    placeKnob(row1.removeFromLeft(w1), driveKnob, driveLbl);
    placeKnob(row1, hpfKnob, hpfLbl);

    const int w2 = row2.getWidth() / 8;
    placeKnob(row2.removeFromLeft(w2), deEssKnob, deEssLbl);
    placeKnob(row2.removeFromLeft(w2), dnReleaseKnob, dnReleaseLbl);
    placeKnob(row2.removeFromLeft(w2), drReleaseKnob, drReleaseLbl);
    placeKnob(row2.removeFromLeft(w2), lowEndKnob, lowEndLbl);
    placeKnob(row2.removeFromLeft(w2), monoMakerKnob, monoMakerLbl);
    placeKnob(row2.removeFromLeft(w2), phaseFixKnob, phaseFixLbl);
    placeKnob(row2.removeFromLeft(w2), dnFloorKnob, dnFloorLbl);
    auto ch = row2.reduced(6);
    channelLbl.setBounds(ch.removeFromTop(16));
    channelModeBox.setBounds(ch.removeFromTop(26));
}

void DistraxEditor::timerCallback()
{
    auto& e = processor.getEngine();
    meters.setLevels(e.getVuLeft(), e.getVuRight(), e.getGainReduction(), e.getCorrelation(),
                     e.isAnalyzing(), e.getAnalyzeProgress());
    analyzeBtn.setButtonText(e.isAnalyzing() ? "LEARNING" : "ANALYZE");

    const int profile = static_cast<int>(processor.getAPVTS().getRawParameterValue("profile")->load());
    for (int i = 0; i < profileButtons.size(); ++i)
        profileButtons[i]->setToggleState(i == profile, juce::dontSendNotification);

    const int mode = static_cast<int>(processor.getAPVTS().getRawParameterValue("soundMode")->load());
    pureBtn.setToggleState(mode == 0, juce::dontSendNotification);
    heatBtn.setToggleState(mode == 1, juce::dontSendNotification);
    deEssBtn.setToggleState(processor.getAPVTS().getRawParameterValue("deEssOn")->load() >= 0.5f, juce::dontSendNotification);

    inputListen.setToggleState(processor.getAPVTS().getRawParameterValue("inputListen")->load() >= 0.5f, juce::dontSendNotification);
    deNoiseListen.setToggleState(processor.getAPVTS().getRawParameterValue("deNoiseListen")->load() >= 0.5f, juce::dontSendNotification);
    deReverbListen.setToggleState(processor.getAPVTS().getRawParameterValue("deReverbListen")->load() >= 0.5f, juce::dontSendNotification);
    transientListen.setToggleState(processor.getAPVTS().getRawParameterValue("transientListen")->load() >= 0.5f, juce::dontSendNotification);
    enhanceListen.setToggleState(processor.getAPVTS().getRawParameterValue("enhanceListen")->load() >= 0.5f, juce::dontSendNotification);
    stereoListen.setToggleState(processor.getAPVTS().getRawParameterValue("stereoListen")->load() >= 0.5f, juce::dontSendNotification);

    analyzeBtn.setEnabled(! e.isAnalyzing());
    repaint();
}

void DistraxEditor::MeterComponent::setLevels(float l, float r, float g, float c, bool a, float p)
{
    vuL = l; vuR = r; gr = g; corr = c; analyzing = a; progress = p;
    repaint();
}

void DistraxEditor::MeterComponent::paint(juce::Graphics& g)
{
    auto bounds = getLocalBounds().toFloat().reduced(4.0f);
    g.setColour(juce::Colour(0xff101010));
    g.fillRoundedRectangle(bounds, 4.0f);
    g.setColour(juce::Colour(0xff3a3a3a));
    g.drawRoundedRectangle(bounds, 4.0f, 1.0f);

    auto vu = bounds.removeFromTop(bounds.getHeight() * 0.58f).reduced(8.0f);
    g.setColour(juce::Colour(0xff1a140c));
    g.fillRoundedRectangle(vu, 3.0f);

    const float level = juce::jlimit(0.0f, 1.0f, (vuL + vuR) * 0.5f * 1.6f);
    const float angle = juce::jmap(level, 0.0f, 1.0f, -0.85f, 0.85f);
    const auto c = juce::Point<float>(vu.getCentreX(), vu.getBottom() - 8.0f);
    const float needle = vu.getHeight() * 0.78f;
    g.setColour(juce::Colour(0xffc8b48a));
    g.drawLine(vu.getX() + 10.0f, vu.getY() + 16.0f, vu.getRight() - 10.0f, vu.getY() + 16.0f, 1.0f);
    g.setColour(DistraxLookAndFeel::silk());
    g.setFont(juce::Font(juce::FontOptions(10.0f, juce::Font::bold)));
    g.drawText("VU", vu.toNearestInt().removeFromTop(14), juce::Justification::centred);

    g.setColour(DistraxLookAndFeel::amber());
    g.drawLine(c.x, c.y, c.x + std::sin(angle) * needle, c.y - std::cos(angle) * needle, 1.8f);
    g.setColour(juce::Colour(0xff2a2a2a));
    g.fillEllipse(c.x - 4.0f, c.y - 4.0f, 8.0f, 8.0f);

    auto leds = bounds.reduced(10.0f, 6.0f);
    g.setColour(DistraxLookAndFeel::silk());
    g.setFont(juce::Font(juce::FontOptions(10.0f, juce::Font::bold)));
    g.drawText("GR / ACT", leds.removeFromTop(14.0f).toNearestInt(), juce::Justification::centred);

    const int segs = 16;
    const float h = leds.getHeight() / static_cast<float>(segs);
    const float act = juce::jlimit(0.0f, 1.0f, (vuL + vuR) * 0.9f);
    const int litAct = juce::roundToInt(act * static_cast<float>(segs));
    const int litGr = juce::roundToInt(juce::jlimit(0.0f, 1.0f, gr) * static_cast<float>(segs));

    for (int i = 0; i < segs; ++i)
    {
        auto seg = juce::Rectangle<float>(leds.getX(), leds.getBottom() - (static_cast<float>(i) + 1.0f) * h + 1.0f,
                                          leds.getWidth() * 0.46f, h - 2.0f);
        auto segR = seg.withX(leds.getX() + leds.getWidth() * 0.54f);
        juce::Colour on = i > 12 ? DistraxLookAndFeel::ledRed() : (i > 8 ? DistraxLookAndFeel::amber() : DistraxLookAndFeel::ledGreen());
        g.setColour(i < litAct ? on : DistraxLookAndFeel::ledOff());
        g.fillRoundedRectangle(seg, 1.5f);
        g.setColour(i < litGr ? DistraxLookAndFeel::amber() : DistraxLookAndFeel::ledOff());
        g.fillRoundedRectangle(segR, 1.5f);
    }

    if (analyzing)
    {
        auto bar = getLocalBounds().toFloat().reduced(8.0f).removeFromBottom(8.0f);
        g.setColour(juce::Colour(0xff2a2a2a));
        g.fillRect(bar);
        g.setColour(DistraxLookAndFeel::amber());
        g.fillRect(bar.withWidth(bar.getWidth() * progress));
    }

    juce::ignoreUnused(corr);
}
