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

    juce::Font getLabelFont(juce::Label& label) override;
    juce::Font getTextButtonFont(juce::TextButton& button, int buttonHeight) override;
    juce::Font getComboBoxFont(juce::ComboBox& box) override;

    static juce::Colour chassis() { return juce::Colour(0xff161616); }
    static juce::Colour panel() { return juce::Colour(0xff1e1e1e); }
    static juce::Colour silk() { return juce::Colour(0xffe8e0d0); }
    static juce::Colour amber() { return juce::Colour(0xffffb347); }
    static juce::Colour ledRed() { return juce::Colour(0xffff3b2f); }
    static juce::Colour ledGreen() { return juce::Colour(0xff3dff7a); }
    static juce::Colour ledOff() { return juce::Colour(0xff2a2a2a); }
};
