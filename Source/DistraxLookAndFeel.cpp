#include "DistraxLookAndFeel.h"

DistraxLookAndFeel::DistraxLookAndFeel()
{
    setColour(juce::Slider::textBoxTextColourId, silk());
    setColour(juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
    setColour(juce::Slider::textBoxBackgroundColourId, juce::Colours::transparentBlack);
    setColour(juce::Label::textColourId, silk());
    setColour(juce::ComboBox::backgroundColourId, juce::Colour(0xff101318));
    setColour(juce::ComboBox::textColourId, silk());
    setColour(juce::ComboBox::outlineColourId, juce::Colour(0xff3a4048));
    setColour(juce::PopupMenu::backgroundColourId, juce::Colour(0xff161a20));
    setColour(juce::PopupMenu::textColourId, silk());
    setColour(juce::PopupMenu::highlightedBackgroundColourId, juce::Colour(0xff3a2a12));
    setColour(juce::TextEditor::backgroundColourId, juce::Colour(0xff101318));
    setColour(juce::TextEditor::textColourId, silk());
    setColour(juce::TextEditor::outlineColourId, juce::Colour(0xff3a4048));
    setColour(juce::CaretComponent::caretColourId, amber());
}

juce::Font DistraxLookAndFeel::getLabelFont(juce::Label& label)
{
    juce::ignoreUnused(label);
    return juce::Font(juce::FontOptions(11.0f, juce::Font::bold));
}

juce::Font DistraxLookAndFeel::getTextButtonFont(juce::TextButton& button, int buttonHeight)
{
    juce::ignoreUnused(button);
    return juce::Font(juce::FontOptions(juce::jlimit(10.0f, 13.0f, static_cast<float>(buttonHeight) * 0.42f), juce::Font::bold));
}

juce::Font DistraxLookAndFeel::getComboBoxFont(juce::ComboBox& box)
{
    juce::ignoreUnused(box);
    return juce::Font(juce::FontOptions(12.0f, juce::Font::bold));
}

juce::Slider::SliderLayout DistraxLookAndFeel::getSliderLayout(juce::Slider& slider)
{
    auto layout = LookAndFeel_V4::getSliderLayout(slider);
    layout.textBoxBounds = layout.textBoxBounds.withHeight(14);
    return layout;
}

void DistraxLookAndFeel::drawLed(juce::Graphics& g, juce::Rectangle<float> bounds, juce::Colour colour, bool on)
{
    g.setColour(juce::Colour(0xff07080a));
    g.fillEllipse(bounds.expanded(1.5f));
    g.setColour(on ? colour : ledOff());
    g.fillEllipse(bounds);
    if (on)
    {
        g.setColour(colour.withAlpha(0.28f));
        g.fillEllipse(bounds.expanded(3.0f));
        g.setColour(juce::Colours::white.withAlpha(0.35f));
        g.fillEllipse(bounds.reduced(bounds.getWidth() * 0.32f).translated(-0.6f, -0.6f));
    }
}

void DistraxLookAndFeel::drawRecessedPanel(juce::Graphics& g, juce::Rectangle<float> bounds, const juce::String& title)
{
    g.setColour(juce::Colour(0xff050608));
    g.fillRoundedRectangle(bounds.translated(0.0f, 1.0f), 5.0f);
    g.setColour(recess());
    g.fillRoundedRectangle(bounds, 5.0f);
    g.setColour(juce::Colour(0xff2a3038));
    g.drawRoundedRectangle(bounds, 5.0f, 1.0f);
    g.setColour(juce::Colour(0x22ffffff));
    g.drawRoundedRectangle(bounds.reduced(1.0f), 4.0f, 1.0f);

    if (title.isNotEmpty())
    {
        g.setColour(silkDim());
        g.setFont(juce::Font(juce::FontOptions(10.0f, juce::Font::bold)));
        g.drawText(title, bounds.toNearestInt().removeFromTop(16).reduced(8, 1), juce::Justification::centredLeft);
    }
}

void DistraxLookAndFeel::drawRotarySlider(juce::Graphics& g, int x, int y, int width, int height,
                                          float sliderPos, float rotaryStartAngle, float rotaryEndAngle,
                                          juce::Slider& slider)
{
    juce::ignoreUnused(slider);
    auto bounds = juce::Rectangle<float>(static_cast<float>(x), static_cast<float>(y),
                                         static_cast<float>(width), static_cast<float>(height)).reduced(3.0f);
    const float radius = juce::jmin(bounds.getWidth(), bounds.getHeight()) * 0.5f;
    const auto centre = bounds.getCentre();
    const float angle = rotaryStartAngle + sliderPos * (rotaryEndAngle - rotaryStartAngle);

    g.setColour(juce::Colour(0x66000000));
    g.fillEllipse(centre.x - radius + 1.5f, centre.y - radius + 2.5f, radius * 2.0f, radius * 2.0f);

    const int ticks = 11;
    for (int i = 0; i < ticks; ++i)
    {
        const float t = static_cast<float>(i) / static_cast<float>(ticks - 1);
        const float a = rotaryStartAngle + t * (rotaryEndAngle - rotaryStartAngle);
        const float inner = radius * 0.92f;
        const float outer = radius * 1.02f;
        g.setColour(i == 0 || i == ticks - 1 ? amber().withAlpha(0.7f) : silkDim().withAlpha(0.55f));
        g.drawLine(centre.x + std::sin(a) * inner, centre.y - std::cos(a) * inner,
                   centre.x + std::sin(a) * outer, centre.y - std::cos(a) * outer, 1.1f);
    }

    juce::ColourGradient skirt(juce::Colour(0xff3c424c), centre.x - radius, centre.y - radius,
                               juce::Colour(0xff12151a), centre.x + radius, centre.y + radius, false);
    g.setGradientFill(skirt);
    g.fillEllipse(centre.x - radius * 0.88f, centre.y - radius * 0.88f, radius * 1.76f, radius * 1.76f);

    g.setColour(juce::Colour(0x66ffffff));
    for (int i = 0; i < 20; ++i)
    {
        const float a = juce::MathConstants<float>::twoPi * static_cast<float>(i) / 20.0f;
        g.drawLine(centre.x + std::cos(a) * radius * 0.70f, centre.y + std::sin(a) * radius * 0.70f,
                   centre.x + std::cos(a) * radius * 0.86f, centre.y + std::sin(a) * radius * 0.86f, 1.5f);
    }

    juce::ColourGradient cap(juce::Colour(0xff2a2f36), centre.x, centre.y - radius * 0.55f,
                             juce::Colour(0xff0b0d10), centre.x, centre.y + radius * 0.55f, false);
    g.setGradientFill(cap);
    g.fillEllipse(centre.x - radius * 0.58f, centre.y - radius * 0.58f, radius * 1.16f, radius * 1.16f);

    juce::Path arc;
    arc.addCentredArc(centre.x, centre.y, radius * 0.64f, radius * 0.64f, 0.0f, rotaryStartAngle, angle, true);
    g.setColour(amber());
    g.strokePath(arc, juce::PathStrokeType(2.4f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    juce::Path pointer;
    pointer.addRoundedRectangle(-1.3f, -radius * 0.52f, 2.6f, radius * 0.30f, 1.0f);
    g.setColour(juce::Colours::white);
    g.fillPath(pointer, juce::AffineTransform::rotation(angle).translated(centre.x, centre.y));

    g.setColour(juce::Colour(0xff4a515c));
    g.drawEllipse(centre.x - radius * 0.88f, centre.y - radius * 0.88f, radius * 1.76f, radius * 1.76f, 1.1f);
}

void DistraxLookAndFeel::drawToggleButton(juce::Graphics& g, juce::ToggleButton& button,
                                          bool shouldDrawButtonAsHighlighted, bool shouldDrawButtonAsDown)
{
    auto bounds = button.getLocalBounds().toFloat().reduced(1.0f);
    const bool on = button.getToggleState();
    const bool listen = button.getButtonText().containsIgnoreCase("LIST");

    g.setColour(juce::Colour(0xff0c0e12));
    g.fillRoundedRectangle(bounds, 3.0f);
    g.setColour(shouldDrawButtonAsHighlighted ? amber().withAlpha(0.65f) : juce::Colour(0xff343a44));
    g.drawRoundedRectangle(bounds, 3.0f, 1.0f);

    auto led = bounds.removeFromLeft(juce::jmin(16.0f, bounds.getHeight())).reduced(3.5f);
    juce::Colour ledColour = listen ? amber() : ledGreen();
    if (shouldDrawButtonAsDown)
        ledColour = ledColour.brighter(0.15f);
    drawLed(g, led, ledColour, on);

    g.setColour(on ? silk() : silkDim());
    g.setFont(juce::Font(juce::FontOptions(10.0f, juce::Font::bold)));
    g.drawFittedText(button.getButtonText(), bounds.toNearestInt().reduced(1, 0), juce::Justification::centredLeft, 1, 0.75f);
}

void DistraxLookAndFeel::drawButtonBackground(juce::Graphics& g, juce::Button& button, const juce::Colour& backgroundColour,
                                              bool shouldDrawButtonAsHighlighted, bool shouldDrawButtonAsDown)
{
    juce::ignoreUnused(backgroundColour);
    auto bounds = button.getLocalBounds().toFloat().reduced(0.5f);
    const bool on = button.getToggleState();
    const auto id = button.getComponentID();

    juce::Colour fill = on ? juce::Colour(0xff2a2114) : juce::Colour(0xff1b1f26);
    juce::Colour led = amber();
    if (id == "pure")
        led = cyan();
    else if (id == "heat")
        led = heat();
    else if (id == "analyze")
        led = amber();

    if (shouldDrawButtonAsDown)
        fill = fill.brighter(0.10f);
    else if (shouldDrawButtonAsHighlighted)
        fill = fill.brighter(0.05f);

    g.setColour(juce::Colour(0xff07080a));
    g.fillRoundedRectangle(bounds.translated(0.0f, 1.0f), 3.5f);
    g.setColour(fill);
    g.fillRoundedRectangle(bounds, 3.5f);
    g.setColour(on ? led.withAlpha(0.9f) : juce::Colour(0xff3c434e));
    g.drawRoundedRectangle(bounds, 3.5f, 1.1f);

    if (id == "profile" || id == "pure" || id == "heat" || id == "deess" || id == "analyze")
    {
        auto ledBounds = juce::Rectangle<float>(bounds.getX() + 6.0f, bounds.getCentreY() - 3.5f, 7.0f, 7.0f);
        drawLed(g, ledBounds, led, on || (id == "analyze" && button.getButtonText() == "LEARNING"));
    }
}

void DistraxLookAndFeel::drawButtonText(juce::Graphics& g, juce::TextButton& button,
                                        bool shouldDrawButtonAsHighlighted, bool shouldDrawButtonAsDown)
{
    juce::ignoreUnused(shouldDrawButtonAsHighlighted, shouldDrawButtonAsDown);
    auto textArea = button.getLocalBounds().reduced(4, 1);
    const auto id = button.getComponentID();
    if (id == "profile" || id == "pure" || id == "heat" || id == "deess" || id == "analyze")
        textArea.removeFromLeft(12);

    g.setFont(getTextButtonFont(button, button.getHeight()));
    juce::Colour text = silk();
    if (button.getToggleState())
    {
        if (id == "pure")
            text = cyan();
        else if (id == "heat")
            text = heat();
        else
            text = amber();
    }
    g.setColour(text);
    g.drawFittedText(button.getButtonText(), textArea, juce::Justification::centred, 1);
}

void DistraxLookAndFeel::drawComboBox(juce::Graphics& g, int width, int height, bool isButtonDown,
                                      int buttonX, int buttonY, int buttonW, int buttonH, juce::ComboBox& box)
{
    juce::ignoreUnused(isButtonDown, buttonX, buttonY, buttonW, buttonH, box);
    auto bounds = juce::Rectangle<float>(0.0f, 0.0f, static_cast<float>(width), static_cast<float>(height)).reduced(0.5f);
    g.setColour(juce::Colour(0xff101318));
    g.fillRoundedRectangle(bounds, 3.0f);
    g.setColour(juce::Colour(0xff3c434e));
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
