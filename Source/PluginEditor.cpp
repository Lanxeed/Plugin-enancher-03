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

void drawHexScrew(juce::Graphics& g, float cx, float cy, float r)
{
    juce::Path hex;
    for (int i = 0; i < 6; ++i)
    {
        const float a = juce::MathConstants<float>::pi / 6.0f + static_cast<float>(i) * juce::MathConstants<float>::pi / 3.0f;
        const float x = cx + std::cos(a) * r;
        const float y = cy + std::sin(a) * r;
        if (i == 0)
            hex.startNewSubPath(x, y);
        else
            hex.lineTo(x, y);
    }
    hex.closeSubPath();
    g.setColour(juce::Colour(0xff8d939c));
    g.fillPath(hex);
    g.setColour(juce::Colour(0xff2a2e34));
    g.strokePath(hex, juce::PathStrokeType(1.0f));
    g.setColour(juce::Colour(0xff1a1d22));
    g.drawLine(cx - r * 0.45f, cy, cx + r * 0.45f, cy, 1.1f);
}

void drawRackEar(juce::Graphics& g, juce::Rectangle<float> ear, bool left)
{
    juce::ColourGradient metal(juce::Colour(0xff3a4048), ear.getX(), ear.getY(),
                               juce::Colour(0xff171a1f), ear.getRight(), ear.getBottom(), false);
    g.setGradientFill(metal);
    g.fillRect(ear);

    g.setColour(juce::Colour(0x18ffffff));
    for (float y = ear.getY(); y < ear.getBottom(); y += 2.0f)
        g.drawHorizontalLine(juce::roundToInt(y), ear.getX(), ear.getRight());

    auto slot = ear.reduced(7.0f, 18.0f);
    g.setColour(juce::Colour(0xff0a0c0f));
    g.fillRoundedRectangle(slot, 4.0f);
    g.setColour(juce::Colour(0xff4a515c));
    g.drawRoundedRectangle(slot, 4.0f, 1.0f);

    const float screwX = left ? ear.getCentreX() : ear.getCentreX();
    drawHexScrew(g, screwX, ear.getY() + 16.0f, 5.5f);
    drawHexScrew(g, screwX, ear.getBottom() - 16.0f, 5.5f);
}
}

DistraxEditor::DistraxEditor(DistraxProcessor& p)
    : AudioProcessorEditor(&p), processor(p)
{
    setLookAndFeel(&lnf);
    setOpaque(true);

    constrainer.setSizeLimits(1000, 420, 1600, 920);
    setConstrainer(&constrainer);
    setResizable(true, true);
    setSize(1160, 440);

    auto addProfile = [this](int index)
    {
        const auto& spec = distrax::profileSpec(index);
        auto* b = profileButtons.add(new juce::TextButton(spec.name));
        b->setComponentID("profile");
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

    auto setupBtn = [this](juce::TextButton& b, const juce::String& id)
    {
        b.setComponentID(id);
        b.setClickingTogglesState(false);
        addAndMakeVisible(b);
    };
    setupBtn(saveBtn, "plain");
    setupBtn(loadBtn, "plain");
    setupBtn(deleteBtn, "plain");
    analyzeBtn.setComponentID("analyze");
    analyzeBtn.setClickingTogglesState(false);
    addAndMakeVisible(analyzeBtn);
    advancedBtn.setComponentID("plain");
    advancedBtn.setClickingTogglesState(true);
    addAndMakeVisible(advancedBtn);

    pureBtn.setComponentID("pure");
    heatBtn.setComponentID("heat");
    deEssBtn.setComponentID("deess");
    pureBtn.setClickingTogglesState(true);
    heatBtn.setClickingTogglesState(true);
    deEssBtn.setClickingTogglesState(true);
    pureBtn.setRadioGroupId(1002);
    heatBtn.setRadioGroupId(1002);
    addAndMakeVisible(pureBtn);
    addAndMakeVisible(heatBtn);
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

    addAndMakeVisible(meters);

    analyzeBtn.onClick = [this] { processor.startAnalyze(); };
    advancedBtn.onClick = [this] { setAdvancedVisible(advancedBtn.getToggleState()); };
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
        auto name = processor.getPresetManager().getCurrentPresetName();
        if (processor.getPresetManager().isFactoryPreset(name) || name.isEmpty())
            name = "User Preset";
        processor.getPresetManager().saveUserPreset(name);
        refreshPresetBox();
    };
    loadBtn.onClick = [this] { processor.getPresetManager().loadPreset(presetBox.getText()); };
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
    resized();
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
    s.setTextBoxStyle(juce::Slider::TextBoxBelow, false, big ? 62 : 54, 14);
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

void DistraxEditor::showAdvancedPanel(bool shouldBeVisible)
{
    setAdvancedVisible(shouldBeVisible);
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
        &channelModeBox, &channelLbl
    };
    for (auto* c : adv)
        c->setVisible(advanced);

    const int targetH = advanced ? 650 : 440;
    if (getHeight() != targetH)
        setSize(getWidth(), targetH);
    else
        resized();
}

void DistraxEditor::paint(juce::Graphics& g)
{
    g.fillAll(juce::Colour(0xff090b0e));

    auto bounds = getLocalBounds().toFloat();
    drawRackEar(g, bounds.removeFromLeft(28.0f), true);
    drawRackEar(g, bounds.removeFromRight(28.0f), false);

    juce::ColourGradient face(juce::Colour(0xff23272e), bounds.getX(), bounds.getY(),
                              juce::Colour(0xff14171c), bounds.getX(), bounds.getBottom(), false);
    g.setGradientFill(face);
    g.fillRect(bounds);

    g.setColour(juce::Colour(0x12ffffff));
    for (int y = 0; y < getHeight(); y += 2)
        g.drawHorizontalLine(y, 28.0f, static_cast<float>(getWidth() - 28));

    g.setColour(juce::Colour(0xff050608));
    g.drawRect(bounds, 1.0f);
    g.setColour(juce::Colour(0x33ffffff));
    g.drawLine(bounds.getX(), bounds.getY(), bounds.getRight(), bounds.getY(), 1.0f);

    DistraxLookAndFeel::drawRecessedPanel(g, headerPanel.toFloat(), {});
    DistraxLookAndFeel::drawRecessedPanel(g, sourcePanel.toFloat(), "SOURCE");
    DistraxLookAndFeel::drawRecessedPanel(g, modePanel.toFloat(), "MODE");
    DistraxLookAndFeel::drawRecessedPanel(g, inputPanel.toFloat(), "INPUT");
    DistraxLookAndFeel::drawRecessedPanel(g, restorePanel.toFloat(), "RESTORE");
    DistraxLookAndFeel::drawRecessedPanel(g, sculptPanel.toFloat(), "SCULPT");
    DistraxLookAndFeel::drawRecessedPanel(g, outputPanel.toFloat(), "OUTPUT");
    DistraxLookAndFeel::drawRecessedPanel(g, meterPanel.toFloat(), "METER");

    if (advanced)
    {
        DistraxLookAndFeel::drawRecessedPanel(g, advMixPanel.toFloat(), "STAGE MIX AND DRIVE");
        DistraxLookAndFeel::drawRecessedPanel(g, advCleanPanel.toFloat(), "CLEANUP AND DYNAMICS");
        DistraxLookAndFeel::drawRecessedPanel(g, advTonePanel.toFloat(), "TONE AND STEREO");
    }

    auto nameplate = headerPanel.reduced(10, 6);
    g.setColour(DistraxLookAndFeel::silk());
    g.setFont(juce::Font(juce::FontOptions(22.0f, juce::Font::bold)));
    g.drawText("DISTRAX 03", nameplate.removeFromLeft(168), juce::Justification::centredLeft);
    auto sub = headerPanel.reduced(10, 6).withTrimmedLeft(168).removeFromLeft(150);
    g.setColour(DistraxLookAndFeel::amber());
    g.setFont(juce::Font(juce::FontOptions(10.0f, juce::Font::bold)));
    g.drawText("LORENZO INNOCENTE", sub.removeFromTop(16), juce::Justification::centredLeft);
    g.setColour(DistraxLookAndFeel::silkDim());
    g.drawText("STEM ENHANCER", sub, juce::Justification::centredLeft);

    const float corr = processor.getEngine().getCorrelation();
    juce::Colour corrColour = DistraxLookAndFeel::ledGreen();
    if (corr < 0.0f)
        corrColour = DistraxLookAndFeel::ledRed();
    else if (corr < 0.35f)
        corrColour = DistraxLookAndFeel::amber();

    auto phaseLed = juce::Rectangle<float>(static_cast<float>(advancedBtn.getX() - 78), 22.0f, 10.0f, 10.0f);
    DistraxLookAndFeel::drawLed(g, phaseLed, corrColour, true);
    g.setColour(DistraxLookAndFeel::silk());
    g.setFont(juce::Font(juce::FontOptions(11.0f, juce::Font::bold)));
    g.drawText("PHASE", advancedBtn.getX() - 64, 18, 52, 18, juce::Justification::centredLeft);

    if (processor.getEngine().isDetectedMono())
        g.drawText("MONO", advancedBtn.getX() - 118, 18, 48, 18, juce::Justification::centredLeft);

    if (processor.getEngine().isAnalyzing())
    {
        g.setColour(DistraxLookAndFeel::amber());
        g.setFont(juce::Font(juce::FontOptions(10.0f, juce::Font::bold)));
        const int pct = juce::roundToInt(processor.getEngine().getAnalyzeProgress() * 100.0f);
        g.drawText("LEARN " + juce::String(pct) + "%", analyzeBtn.getRight() + 6, analyzeBtn.getY(), 78, analyzeBtn.getHeight(),
                   juce::Justification::centredLeft);
    }
}

void DistraxEditor::resized()
{
    auto area = getLocalBounds().reduced(34, 10);

    headerPanel = area.removeFromTop(42);
    auto header = headerPanel.reduced(8, 6);
    header.removeFromLeft(318);
    advancedBtn.setBounds(header.removeFromRight(96).reduced(2, 2));
    header.removeFromRight(86);
    deleteBtn.setBounds(header.removeFromRight(48).reduced(2, 2));
    loadBtn.setBounds(header.removeFromRight(54).reduced(2, 2));
    saveBtn.setBounds(header.removeFromRight(54).reduced(2, 2));
    presetBox.setBounds(header.reduced(4, 2));

    area.removeFromTop(6);
    auto strips = area.removeFromTop(48);
    sourcePanel = strips.removeFromLeft(juce::roundToInt(strips.getWidth() * 0.62f));
    strips.removeFromLeft(6);
    modePanel = strips;

    auto sourceInner = sourcePanel.reduced(8, 16);
    const int pw = sourceInner.getWidth() / 8;
    for (int i = 0; i < profileButtons.size(); ++i)
        profileButtons[i]->setBounds(sourceInner.removeFromLeft(pw).reduced(2, 2));

    auto modeInner = modePanel.reduced(8, 16);
    analyzeBtn.setBounds(modeInner.removeFromLeft(92).reduced(2, 2));
    modeInner.removeFromLeft(72);
    pureBtn.setBounds(modeInner.removeFromLeft(64).reduced(2, 2));
    heatBtn.setBounds(modeInner.removeFromLeft(64).reduced(2, 2));
    deEssBtn.setBounds(modeInner.removeFromLeft(72).reduced(2, 2));

    area.removeFromTop(6);

    if (advanced)
    {
        auto adv = area.removeFromBottom(196);
        layoutAdvanced(adv);
        area.removeFromBottom(6);
    }
    else
    {
        advMixPanel = {};
        advCleanPanel = {};
        advTonePanel = {};
    }

    meterPanel = area.removeFromRight(228);
    meters.setBounds(meterPanel.reduced(8, 18));
    area.removeFromRight(6);

    layoutSimple(area);
}

void DistraxEditor::placeKnobColumn(juce::Rectangle<int> slot, juce::Slider& knob, juce::Label& label,
                                    juce::ToggleButton* onBtn, juce::ToggleButton* listenBtn,
                                    bool reserveSwitchRows)
{
    auto area = slot.reduced(3, 2);
    const bool reserveSwitches = reserveSwitchRows || onBtn != nullptr || listenBtn != nullptr;
    if (reserveSwitches)
    {
        auto onRow = area.removeFromTop(18);
        auto listenRow = area.removeFromTop(18);
        if (onBtn != nullptr)
            onBtn->setBounds(onRow.reduced(1, 0));
        if (listenBtn != nullptr)
            listenBtn->setBounds(listenRow.reduced(1, 0));
        area.removeFromTop(2);
    }

    label.setBounds(area.removeFromBottom(14));
    knob.setBounds(area);
}

void DistraxEditor::layoutSimple(juce::Rectangle<int> area)
{
    const int gap = 6;
    const int inputW = juce::jmax(112, area.getWidth() * 13 / 100);
    const int restoreW = juce::jmax(210, area.getWidth() * 27 / 100);
    const int sculptW = juce::jmax(210, area.getWidth() * 27 / 100);

    inputPanel = area.removeFromLeft(inputW);
    area.removeFromLeft(gap);
    restorePanel = area.removeFromLeft(restoreW);
    area.removeFromLeft(gap);
    sculptPanel = area.removeFromLeft(sculptW);
    area.removeFromLeft(gap);
    outputPanel = area;

    auto inputInner = inputPanel.reduced(6, 18);
    placeKnobColumn(inputInner, inputKnob, inputLbl, &inputOn, &inputListen);

    auto restoreInner = restorePanel.reduced(6, 18);
    const int rw = restoreInner.getWidth() / 2;
    placeKnobColumn(restoreInner.removeFromLeft(rw), deNoiseKnob, deNoiseLbl, &deNoiseOn, &deNoiseListen);
    placeKnobColumn(restoreInner, deReverbKnob, deReverbLbl, &deReverbOn, &deReverbListen);

    auto sculptInner = sculptPanel.reduced(6, 18);
    const int sw = sculptInner.getWidth() / 2;
    placeKnobColumn(sculptInner.removeFromLeft(sw), transientKnob, transientLbl, &transientOn, &transientListen);
    placeKnobColumn(sculptInner, enhanceKnob, enhanceLbl, &enhanceOn, &enhanceListen);

    auto outputInner = outputPanel.reduced(6, 18);
    const int ow = outputInner.getWidth() / 3;
    placeKnobColumn(outputInner.removeFromLeft(ow), stereoKnob, stereoLbl, &stereoOn, &stereoListen);
    placeKnobColumn(outputInner.removeFromLeft(ow), outputKnob, outputLbl, nullptr, nullptr, true);
    placeKnobColumn(outputInner, mixKnob, mixLbl, nullptr, nullptr, true);
}

void DistraxEditor::layoutAdvanced(juce::Rectangle<int> area)
{
    const int gap = 6;
    const int w = (area.getWidth() - gap * 2) / 3;
    advMixPanel = area.removeFromLeft(w);
    area.removeFromLeft(gap);
    advCleanPanel = area.removeFromLeft(w);
    area.removeFromLeft(gap);
    advTonePanel = area;

    auto placeRow = [this](juce::Rectangle<int> panel, std::initializer_list<std::pair<juce::Slider*, juce::Label*>> knobs)
    {
        auto inner = panel.reduced(8, 20);
        const int n = static_cast<int>(knobs.size());
        const int kw = n > 0 ? inner.getWidth() / n : inner.getWidth();
        for (auto& item : knobs)
        {
            auto slot = inner.removeFromLeft(kw);
            placeKnobColumn(slot, *item.first, *item.second, nullptr, nullptr);
        }
    };

    placeRow(advMixPanel, {
        { &deNoiseMix, &deNoiseMixLbl }, { &deReverbMix, &deReverbMixLbl }, { &transientMix, &transientMixLbl },
        { &enhanceMix, &enhanceMixLbl }, { &stereoMix, &stereoMixLbl }, { &driveKnob, &driveLbl }
    });
    placeRow(advCleanPanel, {
        { &hpfKnob, &hpfLbl }, { &dnFloorKnob, &dnFloorLbl }, { &dnReleaseKnob, &dnReleaseLbl },
        { &drReleaseKnob, &drReleaseLbl }, { &deEssKnob, &deEssLbl }
    });

    auto toneInner = advTonePanel.reduced(8, 20);
    auto channelCol = toneInner.removeFromRight(92);
    const int tw = toneInner.getWidth() / 3;
    placeKnobColumn(toneInner.removeFromLeft(tw), lowEndKnob, lowEndLbl, nullptr, nullptr);
    placeKnobColumn(toneInner.removeFromLeft(tw), monoMakerKnob, monoMakerLbl, nullptr, nullptr);
    placeKnobColumn(toneInner, phaseFixKnob, phaseFixLbl, nullptr, nullptr);
    channelLbl.setBounds(channelCol.removeFromTop(16));
    channelModeBox.setBounds(channelCol.removeFromTop(26).reduced(2, 0));
}

void DistraxEditor::timerCallback()
{
    auto& e = processor.getEngine();
    meters.setLevels(e.getVuLeft(), e.getVuRight(), e.getGainReduction(), e.getCorrelation(),
                     e.isAnalyzing(), e.getAnalyzeProgress());
    analyzeBtn.setButtonText(e.isAnalyzing() ? "LEARNING" : "ANALYZE");

    auto* profileValue = processor.getAPVTS().getRawParameterValue("profile");
    auto* modeValue = processor.getAPVTS().getRawParameterValue("soundMode");
    auto* deEssValue = processor.getAPVTS().getRawParameterValue("deEssOn");
    if (profileValue == nullptr || modeValue == nullptr || deEssValue == nullptr)
        return;

    const int profile = static_cast<int>(profileValue->load());
    for (int i = 0; i < profileButtons.size(); ++i)
        profileButtons[i]->setToggleState(i == profile, juce::dontSendNotification);

    const int mode = static_cast<int>(modeValue->load());
    pureBtn.setToggleState(mode == 0, juce::dontSendNotification);
    heatBtn.setToggleState(mode == 1, juce::dontSendNotification);
    deEssBtn.setToggleState(deEssValue->load() >= 0.5f, juce::dontSendNotification);

    auto syncListen = [this](juce::ToggleButton& button, const char* id)
    {
        if (auto* v = processor.getAPVTS().getRawParameterValue(id))
            button.setToggleState(v->load() >= 0.5f, juce::dontSendNotification);
    };
    syncListen(inputListen, "inputListen");
    syncListen(deNoiseListen, "deNoiseListen");
    syncListen(deReverbListen, "deReverbListen");
    syncListen(transientListen, "transientListen");
    syncListen(enhanceListen, "enhanceListen");
    syncListen(stereoListen, "stereoListen");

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
    auto bounds = getLocalBounds().toFloat();

    const float glassW = bounds.getWidth();
    const float glassH = juce::jmin(bounds.getHeight() * 0.62f, glassW / 1.62f);
    auto bezel = juce::Rectangle<float>(bounds.getX(), bounds.getY(), glassW, glassH + 8.0f);
    g.setColour(juce::Colour(0xff07080a));
    g.fillRoundedRectangle(bezel.translated(0.0f, 1.5f), 5.0f);
    g.setColour(juce::Colour(0xff2a2418));
    g.fillRoundedRectangle(bezel, 5.0f);
    g.setColour(juce::Colour(0xff5a4a32));
    g.drawRoundedRectangle(bezel, 5.0f, 1.2f);

    auto glass = bezel.reduced(5.0f, 4.0f);
    juce::ColourGradient lamp(juce::Colour(0xfff6e2b4), glass.getCentreX(), glass.getY(),
                              juce::Colour(0xffd2a45a), glass.getCentreX(), glass.getBottom(), false);
    g.setGradientFill(lamp);
    g.fillRoundedRectangle(glass, 3.0f);

    const float pivotX = glass.getCentreX();
    const float pivotY = glass.getBottom() + glass.getHeight() * 0.38f;
    const float maxAngle = juce::degreesToRadians(41.0f);
    float radius = (glass.getWidth() * 0.425f) / std::sin(maxAngle);
    const float topLimit = glass.getY() + 26.0f;
    radius = juce::jmin(radius, pivotY - topLimit);

    auto vuNorm = [](float db)
    {
        const float marks[] = { -20.0f, -10.0f, -7.0f, -5.0f, -3.0f, 0.0f, 3.0f };
        const float norms[] = { 0.00f, 0.30f, 0.44f, 0.55f, 0.66f, 0.78f, 1.00f };
        if (db <= marks[0])
            return 0.0f;
        if (db >= marks[6])
            return 1.0f;
        for (int i = 0; i < 6; ++i)
        {
            if (db <= marks[i + 1])
            {
                const float t = (db - marks[i]) / (marks[i + 1] - marks[i]);
                return norms[i] + t * (norms[i + 1] - norms[i]);
            }
        }
        return 1.0f;
    };

    auto angleForDb = [&](float db)
    {
        return juce::jmap(vuNorm(db), 0.0f, 1.0f, -maxAngle, maxAngle);
    };

    auto pointOnArc = [&](float angle, float r)
    {
        return juce::Point<float>(pivotX + std::sin(angle) * r, pivotY - std::cos(angle) * r);
    };

    {
        juce::Graphics::ScopedSaveState clip(g);
        g.reduceClipRegion(glass.toNearestInt());

        juce::Path blackArc;
        blackArc.addCentredArc(pivotX, pivotY, radius, radius, 0.0f, angleForDb(-20.0f), angleForDb(0.0f), true);
        g.setColour(juce::Colour(0xff2a2116));
        g.strokePath(blackArc, juce::PathStrokeType(1.6f));

        juce::Path redArc;
        redArc.addCentredArc(pivotX, pivotY, radius, radius, 0.0f, angleForDb(0.0f), angleForDb(3.0f), true);
        g.setColour(juce::Colour(0xffb01d16));
        g.strokePath(redArc, juce::PathStrokeType(3.2f));

        const float minorDb[] = { -15.0f, -8.5f, -6.0f, -4.0f, -2.0f, -1.0f, 1.0f, 2.0f };
        g.setColour(juce::Colour(0xff3a2e1c));
        for (float db : minorDb)
        {
            const float a = angleForDb(db);
            const auto a0 = pointOnArc(a, radius - 5.0f);
            const auto a1 = pointOnArc(a, radius + 1.0f);
            g.drawLine(a0.x, a0.y, a1.x, a1.y, 1.0f);
        }

        const float majorDb[] = { -20.0f, -10.0f, -7.0f, -5.0f, -3.0f, 0.0f, 3.0f };
        const char* majorTx[] = { "-20", "-10", "-7", "-5", "-3", "0", "+3" };
        g.setFont(juce::Font(juce::FontOptions(10.0f, juce::Font::bold)));
        for (int i = 0; i < 7; ++i)
        {
            const float a = angleForDb(majorDb[i]);
            const auto t0 = pointOnArc(a, radius - 8.0f);
            const auto t1 = pointOnArc(a, radius + 3.0f);
            g.setColour(majorDb[i] >= 0.0f ? juce::Colour(0xff9a1c14) : juce::Colour(0xff241c12));
            g.drawLine(t0.x, t0.y, t1.x, t1.y, 1.5f);

            auto lp = pointOnArc(a, radius + 13.0f);
            if (i == 0)
                lp.x += 8.0f;
            else if (i == 6)
                lp.x -= 6.0f;
            auto labelBox = juce::Rectangle<float>(lp.x - 12.0f, lp.y - 7.0f, 24.0f, 13.0f);
            labelBox = labelBox.constrainedWithin(glass.reduced(3.0f, 2.0f));
            g.setColour(majorDb[i] >= 0.0f ? juce::Colour(0xff9a1c14) : juce::Colour(0xff2a2116));
            g.drawText(majorTx[i], labelBox.toNearestInt(), juce::Justification::centred);
        }

        g.setColour(juce::Colour(0xff3a2a16));
        g.setFont(juce::Font(juce::FontOptions(13.0f, juce::Font::bold)));
        g.drawText("VU",
                   juce::Rectangle<float>(glass.getCentreX() - 18.0f, glass.getBottom() - 22.0f, 36.0f, 16.0f).toNearestInt(),
                   juce::Justification::centred);

        const float amp = juce::jmax(1.0e-6f, (vuL + vuR) * 0.5f);
        const float vuDb = juce::jlimit(-20.0f, 3.0f, 20.0f * std::log10(amp) + 18.0f);
        const float needleAngle = angleForDb(vuDb);
        const auto tip = pointOnArc(needleAngle, radius - 2.0f);
        const auto shadowTip = tip.translated(1.1f, 1.2f);

        juce::Path shadow;
        shadow.startNewSubPath(pivotX + 1.1f, pivotY + 1.2f);
        shadow.lineTo(shadowTip.x, shadowTip.y);
        g.setColour(juce::Colour(0x55000000));
        g.strokePath(shadow, juce::PathStrokeType(2.4f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

        juce::Path needle;
        const float px = std::cos(needleAngle);
        const float py = std::sin(needleAngle);
        needle.startNewSubPath(pivotX - px * 1.5f, pivotY - py * 1.5f);
        needle.lineTo(tip.x - px * 0.4f, tip.y - py * 0.4f);
        needle.lineTo(tip.x + px * 0.4f, tip.y + py * 0.4f);
        needle.lineTo(pivotX + px * 1.5f, pivotY + py * 1.5f);
        needle.closeSubPath();
        g.setColour(vuDb >= 0.0f ? juce::Colour(0xff7a1612) : juce::Colour(0xff1a120c));
        g.fillPath(needle);
    }

    juce::ColourGradient glassShine(juce::Colour(0x55ffffff), glass.getX(), glass.getY(),
                                    juce::Colours::transparentWhite, glass.getX(), glass.getY() + glass.getHeight() * 0.38f, false);
    g.setGradientFill(glassShine);
    g.fillRoundedRectangle(glass.withHeight(glass.getHeight() * 0.34f), 3.0f);

    g.setColour(juce::Colour(0xff1a140c));
    g.fillEllipse(glass.getCentreX() - 5.0f, glass.getBottom() - 7.0f, 10.0f, 10.0f);
    g.setColour(juce::Colour(0xffc5c0b4));
    g.fillEllipse(glass.getCentreX() - 2.4f, glass.getBottom() - 4.4f, 4.8f, 4.8f);

    bounds.removeFromTop(bezel.getHeight() + 8.0f);

    auto drawBar = [&g](juce::Rectangle<float> row, const juce::String& name, float amount)
    {
        g.setColour(DistraxLookAndFeel::silkDim());
        g.setFont(juce::Font(juce::FontOptions(9.0f, juce::Font::bold)));
        auto label = row.removeFromLeft(26.0f);
        g.drawText(name, label.toNearestInt(), juce::Justification::centredLeft);

        const int segs = 16;
        const float w = row.getWidth() / static_cast<float>(segs);
        const int lit = juce::roundToInt(juce::jlimit(0.0f, 1.0f, amount) * static_cast<float>(segs));
        for (int i = 0; i < segs; ++i)
        {
            auto seg = juce::Rectangle<float>(row.getX() + static_cast<float>(i) * w + 1.0f,
                                              row.getY() + 2.0f, w - 2.0f, row.getHeight() - 4.0f);
            juce::Colour on = DistraxLookAndFeel::ledGreen();
            if (i >= 13)
                on = DistraxLookAndFeel::ledRed();
            else if (i >= 10)
                on = DistraxLookAndFeel::heat();
            else if (i >= 7)
                on = DistraxLookAndFeel::amber();
            g.setColour(i < lit ? on : DistraxLookAndFeel::ledOff());
            g.fillRoundedRectangle(seg, 1.2f);
        }
        return row;
    };

    const auto grRow = drawBar(bounds.removeFromTop(16.0f), "GR", gr);
    drawBar(bounds.removeFromTop(16.0f), "ACT", juce::jlimit(0.0f, 1.0f, (vuL + vuR) * 0.9f));

    auto scale = bounds.removeFromTop(12.0f);
    scale.removeFromLeft(26.0f);
    g.setColour(DistraxLookAndFeel::silkDim());
    g.setFont(juce::Font(juce::FontOptions(8.0f, juce::Font::bold)));
    const char* ledMarks[] = { "-20", "-10", "-6", "-3", "0", "+3" };
    const float ledPos[] = { 0.02f, 0.30f, 0.50f, 0.66f, 0.82f, 0.98f };
    for (int i = 0; i < 6; ++i)
    {
        const float x = scale.getX() + ledPos[i] * scale.getWidth();
        auto box = juce::Rectangle<float>(x - 11.0f, scale.getY(), 22.0f, 12.0f).constrainedWithin(scale);
        g.drawText(ledMarks[i], box.toNearestInt(), juce::Justification::centred);
    }

    if (analyzing)
    {
        auto bar = bounds.removeFromBottom(6.0f);
        g.setColour(juce::Colour(0xff24282e));
        g.fillRect(bar);
        g.setColour(DistraxLookAndFeel::amber());
        g.fillRect(bar.withWidth(bar.getWidth() * progress));
    }

    juce::ignoreUnused(corr, grRow);
}
