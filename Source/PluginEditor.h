#pragma once

#include "DistraxLookAndFeel.h"
#include "PluginProcessor.h"

#include <juce_gui_basics/juce_gui_basics.h>

class DistraxEditor : public juce::AudioProcessorEditor,
                      private juce::Timer
{
public:
    explicit DistraxEditor(DistraxProcessor&);
    ~DistraxEditor() override;

    void paint(juce::Graphics&) override;
    void resized() override;
    void showAdvancedPanel(bool shouldBeVisible);

private:
    class MeterComponent : public juce::Component
    {
    public:
        void setLevels(float vuL, float vuR, float gr, float corr, bool analyzing, float progress);
        void paint(juce::Graphics&) override;

    private:
        float vuL = 0.0f, vuR = 0.0f, gr = 0.0f, corr = 1.0f;
        bool analyzing = false;
        float progress = 0.0f;
    };

    void timerCallback() override;
    void refreshPresetBox();
    void setAdvancedVisible(bool shouldBeVisible);
    void layoutSimple(juce::Rectangle<int> area);
    void layoutAdvanced(juce::Rectangle<int> area);
    void styleKnob(juce::Slider& s, bool big);
    void attachKnob(juce::Slider& s, const juce::String& id, std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment>& att);
    void attachButton(juce::ToggleButton& b, const juce::String& id, std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment>& att);
    void placeKnobColumn(juce::Rectangle<int> slot, juce::Slider& knob, juce::Label& label,
                         juce::ToggleButton* onBtn, juce::ToggleButton* listenBtn,
                         bool reserveSwitchRows = false);

    DistraxProcessor& processor;
    DistraxLookAndFeel lnf;

    juce::ComboBox presetBox;
    juce::TextButton saveBtn { "SAVE" }, loadBtn { "LOAD" }, deleteBtn { "DEL" };
    juce::TextButton advancedBtn { "ADVANCED" };
    juce::TextButton analyzeBtn { "ANALYZE" };
    juce::TextButton pureBtn { "PURE" }, heatBtn { "HEAT" };
    juce::TextButton deEssBtn { "DE-ESS" };
    juce::OwnedArray<juce::TextButton> profileButtons;

    juce::Slider inputKnob, deNoiseKnob, deReverbKnob, transientKnob, enhanceKnob, stereoKnob, outputKnob, mixKnob;
    juce::Label inputLbl, deNoiseLbl, deReverbLbl, transientLbl, enhanceLbl, stereoLbl, outputLbl, mixLbl;

    juce::ToggleButton inputOn { "ON" }, deNoiseOn { "ON" }, deReverbOn { "ON" }, transientOn { "ON" }, enhanceOn { "ON" }, stereoOn { "ON" };
    juce::ToggleButton inputListen { "LISTEN" }, deNoiseListen { "LISTEN" }, deReverbListen { "LISTEN" };
    juce::ToggleButton transientListen { "LISTEN" }, enhanceListen { "LISTEN" }, stereoListen { "LISTEN" };

    juce::Slider deNoiseMix, deReverbMix, transientMix, enhanceMix, stereoMix;
    juce::Slider driveKnob, hpfKnob, deEssKnob, dnReleaseKnob, drReleaseKnob, lowEndKnob, monoMakerKnob, phaseFixKnob, dnFloorKnob;
    juce::ComboBox channelModeBox;

    juce::Label deNoiseMixLbl, deReverbMixLbl, transientMixLbl, enhanceMixLbl, stereoMixLbl;
    juce::Label driveLbl, hpfLbl, deEssLbl, dnReleaseLbl, drReleaseLbl, lowEndLbl, monoMakerLbl, phaseFixLbl, dnFloorLbl, channelLbl;

    MeterComponent meters;
    juce::TooltipWindow tooltipWindow { this, 400 };

    using SliderAtt = juce::AudioProcessorValueTreeState::SliderAttachment;
    using ButtonAtt = juce::AudioProcessorValueTreeState::ButtonAttachment;
    using ComboAtt = juce::AudioProcessorValueTreeState::ComboBoxAttachment;

    std::unique_ptr<SliderAtt> inputAtt, deNoiseAtt, deReverbAtt, transientAtt, enhanceAtt, stereoAtt, outputAtt, mixAtt;
    std::unique_ptr<SliderAtt> deNoiseMixAtt, deReverbMixAtt, transientMixAtt, enhanceMixAtt, stereoMixAtt;
    std::unique_ptr<SliderAtt> driveAtt, hpfAtt, deEssAtt, dnReleaseAtt, drReleaseAtt, lowEndAtt, monoMakerAtt, phaseFixAtt, dnFloorAtt;
    std::unique_ptr<ButtonAtt> inputOnAtt, deNoiseOnAtt, deReverbOnAtt, transientOnAtt, enhanceOnAtt, stereoOnAtt;
    std::unique_ptr<ComboAtt> channelAtt;

    juce::Rectangle<int> headerPanel, sourcePanel, modePanel;
    juce::Rectangle<int> inputPanel, restorePanel, sculptPanel, outputPanel, meterPanel;
    juce::Rectangle<int> advMixPanel, advCleanPanel, advTonePanel;

    bool advanced = false;
    juce::ComponentBoundsConstrainer constrainer;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(DistraxEditor)
};
