#include "DistraxLookAndFeel.h"

DistraxLookAndFeel::DistraxLookAndFeel()
{
    setColour(juce::Slider::textBoxTextColourId, silk());
    setColour(juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
    setColour(juce::Label::textColourId, silk());
    setColour(juce::ComboBox::backgroundColourId, juce::Colour(0xff121212));
    setColour(juce::ComboBox::textColourId, silk());
    setColour(juce::ComboBox::outlineColourId, juce::Colour(0xff3a3a3a));
    setColour(juce::PopupMenu::backgroundColourId, juce::Colour(0xff1a1a1a));
    setColour(juce::PopupMenu::textColourId, silk());
    setColour(juce::PopupMenu::highlightedBackgroundColourId, juce::Colour(0xff3a2a12));
    setColour(juce::TextEditor::backgroundColourId, juce::Colour(0xff101010));
    setColour(juce::TextEditor::textColourId, silk());
    setColour(juce::TextEditor::outlineColourId, juce::Colour(0xff3a3a3a));
    setColour(juce::CaretComponent::caretColourId, amber());
}

juce::Font DistraxLookAndFeel::getLabelFont(juce::Label& label)
{
    juce::ignoreUnused(label);
    return juce::Font(juce::FontOptions(12.0f, juce::Font::bold));
}

juce::Font DistraxLookAndFeel::getTextButtonFont(juce::TextButton& button, int buttonHeight)
{
    juce::ignoreUnused(button);
    return juce::Font(juce::FontOptions(juce::jlimit(10.0f, 14.0f, buttonHeight * 0.42f), juce::Font::bold));
}

juce::Font DistraxLookAndFeel::getComboBoxFont(juce::ComboBox& box)
{
    juce::ignoreUnused(box);
    return juce::Font(juce::FontOptions(13.0f, juce::Font::bold));
}

void DistraxLookAndFeel::drawRotarySlider(juce::Graphics& g, int x, int y, int width, int height,
                                          float sliderPos, float rotaryStartAngle, float rotaryEndAngle,
                                          juce::Slider& slider)
{
    juce::ignoreUnused(slider);
    const auto bounds = juce::Rectangle<float>(static_cast<float>(x), static_cast<float>(y),
                                               static_cast<float>(width), static_cast<float>(height)).reduced(4.0f);
    const float radius = juce::jmin(bounds.getWidth(), bounds.getHeight()) * 0.5f;
    const auto centre = bounds.getCentre();
    const float angle = rotaryStartAngle + sliderPos * (rotaryEndAngle - rotaryStartAngle);

    g.setColour(juce::Colour(0xff0c0c0c));
    g.fillEllipse(centre.x - radius, centre.y - radius, radius * 2.0f, radius * 2.0f);

    juce::ColourGradient metal(juce::Colour(0xff3a3a3a), centre.x, centre.y - radius,
                               juce::Colour(0xff141414), centre.x, centre.y + radius, false);
    g.setGradientFill(metal);
    g.fillEllipse(centre.x - radius + 2.0f, centre.y - radius + 2.0f, (radius - 2.0f) * 2.0f, (radius - 2.0f) * 2.0f);

    const int flutes = 18;
    g.setColour(juce::Colour(0x55ffffff));
    for (int i = 0; i < flutes; ++i)
    {
        const float a = juce::MathConstants<float>::twoPi * static_cast<float>(i) / static_cast<float>(flutes);
        const float inner = radius * 0.78f;
        const float outer = radius * 0.96f;
        g.drawLine(centre.x + std::cos(a) * inner, centre.y + std::sin(a) * inner,
                   centre.x + std::cos(a) * outer, centre.y + std::sin(a) * outer, 1.4f);
    }

    g.setColour(juce::Colour(0xff0a0a0a));
    g.fillEllipse(centre.x - radius * 0.62f, centre.y - radius * 0.62f, radius * 1.24f, radius * 1.24f);

    juce::Path arc;
    arc.addCentredArc(centre.x, centre.y, radius * 0.70f, radius * 0.70f, 0.0f, rotaryStartAngle, angle, true);
    g.setColour(amber().withAlpha(0.9f));
    g.strokePath(arc, juce::PathStrokeType(2.2f));

    juce::Path pointer;
    pointer.addRoundedRectangle(-1.4f, -radius * 0.58f, 2.8f, radius * 0.34f, 1.0f);
    g.setColour(silk());
    g.fillPath(pointer, juce::AffineTransform::rotation(angle).translated(centre.x, centre.y));

    g.setColour(juce::Colour(0xff2a2a2a));
    g.drawEllipse(centre.x - radius, centre.y - radius, radius * 2.0f, radius * 2.0f, 1.2f);
}

void DistraxLookAndFeel::drawToggleButton(juce::Graphics& g, juce::ToggleButton& button,
                                          bool shouldDrawButtonAsHighlighted, bool shouldDrawButtonAsDown)
{
    auto bounds = button.getLocalBounds().toFloat().reduced(1.0f);
    const bool on = button.getToggleState();
    const bool listen = button.getButtonText().containsIgnoreCase("LIST")
                        || button.getButtonText().containsIgnoreCase("SOLO");

    g.setColour(juce::Colour(0xff101010));
    g.fillRoundedRectangle(bounds, 3.0f);
    g.setColour(shouldDrawButtonAsHighlighted ? amber().withAlpha(0.7f) : juce::Colour(0xff3a3a3a));
    g.drawRoundedRectangle(bounds, 3.0f, 1.0f);

    auto led = bounds.removeFromLeft(bounds.getHeight()).reduced(5.0f);
    juce::Colour ledColour = ledOff();
    if (on)
        ledColour = listen ? amber() : ledGreen();
    if (shouldDrawButtonAsDown)
        ledColour = ledColour.brighter(0.2f);

    g.setColour(ledColour);
    g.fillEllipse(led);
    if (on)
    {
        g.setColour(ledColour.withAlpha(0.35f));
        g.fillEllipse(led.expanded(3.0f));
    }

    g.setColour(silk());
    g.setFont(juce::Font(juce::FontOptions(11.0f, juce::Font::bold)));
    g.drawFittedText(button.getButtonText(), bounds.toNearestInt().reduced(2, 0), juce::Justification::centredLeft, 1);
}

void DistraxLookAndFeel::drawButtonBackground(juce::Graphics& g, juce::Button& button, const juce::Colour& backgroundColour,
                                              bool shouldDrawButtonAsHighlighted, bool shouldDrawButtonAsDown)
{
    juce::ignoreUnused(backgroundColour);
    auto bounds = button.getLocalBounds().toFloat().reduced(0.5f);
    const bool on = button.getToggleState();
    juce::Colour fill = on ? juce::Colour(0xff3a2410) : juce::Colour(0xff222222);
    if (shouldDrawButtonAsDown)
        fill = fill.brighter(0.12f);
    else if (shouldDrawButtonAsHighlighted)
        fill = fill.brighter(0.06f);

    g.setColour(fill);
    g.fillRoundedRectangle(bounds, 3.0f);
    g.setColour(on ? amber() : juce::Colour(0xff4a4a4a));
    g.drawRoundedRectangle(bounds, 3.0f, 1.1f);
}

void DistraxLookAndFeel::drawButtonText(juce::Graphics& g, juce::TextButton& button,
                                        bool shouldDrawButtonAsHighlighted, bool shouldDrawButtonAsDown)
{
    juce::ignoreUnused(shouldDrawButtonAsHighlighted, shouldDrawButtonAsDown);
    g.setFont(getTextButtonFont(button, button.getHeight()));
    g.setColour(button.getToggleState() ? amber() : silk());
    g.drawFittedText(button.getButtonText(), button.getLocalBounds().reduced(3), juce::Justification::centred, 1);
}

void DistraxLookAndFeel::drawComboBox(juce::Graphics& g, int width, int height, bool isButtonDown,
                                      int buttonX, int buttonY, int buttonW, int buttonH, juce::ComboBox& box)
{
    juce::ignoreUnused(isButtonDown, buttonX, buttonY, buttonW, buttonH, box);
    auto bounds = juce::Rectangle<float>(0.0f, 0.0f, static_cast<float>(width), static_cast<float>(height)).reduced(0.5f);
    g.setColour(juce::Colour(0xff121212));
    g.fillRoundedRectangle(bounds, 3.0f);
    g.setColour(juce::Colour(0xff4a4a4a));
    g.drawRoundedRectangle(bounds, 3.0f, 1.0f);

    juce::Path arrow;
    const float cx = static_cast<float>(width) - 12.0f;
    const float cy = static_cast<float>(height) * 0.5f;
    arrow.addTriangle(cx - 4.0f, cy - 2.0f, cx + 4.0f, cy - 2.0f, cx, cy + 3.0f);
    g.setColour(amber());
    g.fillPath(arrow);
}

void DistraxLookAndFeel::drawLabel(juce::Graphics& g, juce::Label& label)
{
    g.setColour(label.findColour(juce::Label::textColourId));
    g.setFont(label.getFont());
    g.drawFittedText(label.getText(), label.getLocalBounds(), label.getJustificationType(), 1);
}
