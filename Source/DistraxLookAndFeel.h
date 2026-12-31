#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

class DistraxLookAndFeel : public juce::LookAndFeel_V4
{
public:
    DistraxLookAndFeel();

    void drawRotarySlider(juce::Graphics& g, int x, int y, int width, int height,
                          float sliderPos, float rotaryStartAngle, float rotaryEndAngle,
                          juce::Slider& slider) override;

    void drawToggleButton(juce::Graphics& g, juce::ToggleButton& button,
                          bool shouldDrawButtonAsHighlighted, bool shouldDrawButtonAsDown) override;

    void drawButtonBackground(juce::Graphics& g, juce::Button& button, const juce::Colour& backgroundColour,
                              bool shouldDrawButtonAsHighlighted, bool shouldDrawButtonAsDown) override;

    void drawButtonText(juce::Graphics& g, juce::TextButton& button,
                        bool shouldDrawButtonAsHighlighted, bool shouldDrawButtonAsDown) override;

    void drawComboBox(juce::Graphics& g, int width, int height, bool isButtonDown,
                      int buttonX, int buttonY, int buttonW, int buttonH, juce::ComboBox& box) override;

    void drawLabel(juce::Graphics& g, juce::Label& label) override;
    void drawLinearSlider(juce::Graphics&, int, int, int, int, float, float, float,
                          juce::Slider::SliderStyle, juce::Slider&) override {}

    juce::Font getLabelFont(juce::Label& label) override;
    juce::Font getTextButtonFont(juce::TextButton& button, int buttonHeight) override;
    juce::Font getComboBoxFont(juce::ComboBox& box) override;
    juce::Slider::SliderLayout getSliderLayout(juce::Slider& slider) override;

    static juce::Colour chassis() { return juce::Colour(0xff121418); }
    static juce::Colour face() { return juce::Colour(0xff1a1d22); }
    static juce::Colour recess() { return juce::Colour(0xff0f1115); }
    static juce::Colour silk() { return juce::Colour(0xfff0e6d2); }
    static juce::Colour silkDim() { return juce::Colour(0xffb7ad9c); }
    static juce::Colour amber() { return juce::Colour(0xffffb347); }
    static juce::Colour heat() { return juce::Colour(0xffff6a2a); }
    static juce::Colour cyan() { return juce::Colour(0xff7ad7ff); }
    static juce::Colour ledRed() { return juce::Colour(0xffff3b2f); }
    static juce::Colour ledGreen() { return juce::Colour(0xff3dff7a); }
    static juce::Colour ledOff() { return juce::Colour(0xff24282e); }

    static void drawLed(juce::Graphics& g, juce::Rectangle<float> bounds, juce::Colour colour, bool on);
    static void drawRecessedPanel(juce::Graphics& g, juce::Rectangle<float> bounds, const juce::String& title);
};
