#include "AmberLookAndFeel.h"

const juce::Colour AmberLookAndFeel::outer{0xff1c1a17};
const juce::Colour AmberLookAndFeel::card{0xff27231f};
const juce::Colour AmberLookAndFeel::border{0xff3b352e};
const juce::Colour AmberLookAndFeel::amber{0xffe8a44a};
const juce::Colour AmberLookAndFeel::ringTrack{0xff332d27};
const juce::Colour AmberLookAndFeel::bodyLight{0xff3f3830};
const juce::Colour AmberLookAndFeel::bodyDark{0xff1f1c19};
const juce::Colour AmberLookAndFeel::bodyEdge{0xff5b5145};
const juce::Colour AmberLookAndFeel::textMain{0xffece6dc};
const juce::Colour AmberLookAndFeel::textLabel{0xffb3aa9c};
const juce::Colour AmberLookAndFeel::textDim{0xff7d7468};
const juce::Colour AmberLookAndFeel::boxFill{0xff141210};
const juce::Colour AmberLookAndFeel::boxEdge{0xff4a443d};

namespace
{
const juce::Identifier kValueBoxProp{"amberValueBox"};
constexpr float kRingStroke = 5.0f;
} // namespace

AmberLookAndFeel::AmberLookAndFeel()
{
    // Slider text boxes
    setColour(juce::Slider::textBoxTextColourId, textMain);
    setColour(juce::Slider::textBoxBackgroundColourId, boxFill);
    setColour(juce::Slider::textBoxOutlineColourId, boxEdge);
    setColour(juce::Slider::textBoxHighlightColourId, amber.withAlpha(0.35f));

    // Labels
    setColour(juce::Label::textColourId, textLabel);
    setColour(juce::Label::textWhenEditingColourId, textMain);

    // Text editing (value box when typing)
    setColour(juce::TextEditor::backgroundColourId, boxFill);
    setColour(juce::TextEditor::textColourId, textMain);
    setColour(juce::TextEditor::highlightColourId, amber.withAlpha(0.35f));
    setColour(juce::TextEditor::highlightedTextColourId, textMain);
    setColour(juce::TextEditor::outlineColourId, boxEdge);
    setColour(juce::TextEditor::focusedOutlineColourId, amber);
    setColour(juce::CaretComponent::caretColourId, amber);

    // Combo boxes: text only
    setColour(juce::ComboBox::textColourId, textLabel);
    setColour(juce::ComboBox::backgroundColourId, juce::Colours::transparentBlack);
    setColour(juce::ComboBox::outlineColourId, juce::Colours::transparentBlack);
    setColour(juce::ComboBox::arrowColourId, juce::Colours::transparentBlack);
    setColour(juce::ComboBox::focusedOutlineColourId, juce::Colours::transparentBlack);

    // Pop-up menus
    setColour(juce::PopupMenu::backgroundColourId, card);
    setColour(juce::PopupMenu::textColourId, textMain);
    setColour(juce::PopupMenu::highlightedBackgroundColourId, amber.withAlpha(0.25f));
    setColour(juce::PopupMenu::highlightedTextColourId, textMain);
}

juce::Font AmberLookAndFeel::monoFont(float height)
{
    return juce::Font(juce::FontOptions(juce::Font::getDefaultMonospacedFontName(), height, juce::Font::plain));
}

juce::Font AmberLookAndFeel::titleFont(float height)
{
    return juce::Font(juce::FontOptions(height, juce::Font::bold).withKerningFactor(0.25f));
}

// --- Knob ------------------------------------------------------------------------

void AmberLookAndFeel::drawRotarySlider(juce::Graphics& g, int x, int y, int width, int height, float sliderPos,
                                        float startAngle, float endAngle, juce::Slider& slider)
{
    const auto bounds = juce::Rectangle<int>(x, y, width, height).toFloat();
    const auto centre = bounds.getCentre();
    const auto ringRadius = juce::jmin(bounds.getWidth(), bounds.getHeight()) * 0.5f - 8.0f;
    const auto bodyRadius = ringRadius * 0.74f;

    auto angleOf = [&](float proportion) { return startAngle + proportion * (endAngle - startAngle); };
    auto pointAt = [&](float radius, float angle)
    { return centre.translated(radius * std::sin(angle), -radius * std::cos(angle)); };

    const auto valueAngle = angleOf(sliderPos);
    const auto zeroProportion = static_cast<float>(juce::jlimit(0.0, 1.0, slider.valueToProportionOfLength(0.0)));
    const auto zeroAngle = angleOf(zeroProportion);

    const juce::PathStrokeType ringStroke(kRingStroke, juce::PathStrokeType::curved, juce::PathStrokeType::rounded);

    // Ring track
    juce::Path track;
    track.addCentredArc(centre.x, centre.y, ringRadius, ringRadius, 0.0f, startAngle, endAngle, true);
    g.setColour(ringTrack);
    g.strokePath(track, ringStroke);

    // Bipolar value arc, from 0 dB to the current value
    if (std::abs(valueAngle - zeroAngle) > 0.001f)
    {
        juce::Path arc;
        arc.addCentredArc(centre.x, centre.y, ringRadius, ringRadius, 0.0f, juce::jmin(zeroAngle, valueAngle),
                          juce::jmax(zeroAngle, valueAngle), true);
        g.setColour(amber);
        g.strokePath(arc, ringStroke);
    }

    // Dot on the value
    const auto dot = pointAt(ringRadius, valueAngle);
    g.setColour(amber);
    g.fillEllipse(juce::Rectangle<float>(13.0f, 13.0f).withCentre(dot));

    // Body
    const auto body = juce::Rectangle<float>(bodyRadius * 2.0f, bodyRadius * 2.0f).withCentre(centre);
    juce::ColourGradient grad(bodyLight, centre.x - bodyRadius * 0.25f, centre.y - bodyRadius * 0.35f, bodyDark,
                              centre.x, centre.y + bodyRadius, true);
    g.setGradientFill(grad);
    g.fillEllipse(body);
    g.setColour(bodyEdge);
    g.drawEllipse(body.reduced(0.75f), 1.5f);

    // Pointer
    juce::Path pointer;
    const auto p1 = pointAt(bodyRadius * 0.58f, valueAngle);
    const auto p2 = pointAt(bodyRadius * 0.86f, valueAngle);
    pointer.startNewSubPath(p1);
    pointer.lineTo(p2);
    g.setColour(amber);
    g.strokePath(pointer, juce::PathStrokeType(5.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
}

// --- Fader -----------------------------------------------------------------------

int AmberLookAndFeel::getSliderThumbRadius(juce::Slider& slider)
{
    if (slider.getSliderStyle() == juce::Slider::LinearVertical)
        return 14; // half the fader cap height, so the cap stays inside the track
    return LookAndFeel_V4::getSliderThumbRadius(slider);
}

void AmberLookAndFeel::drawLinearSlider(juce::Graphics& g, int x, int y, int width, int height, float sliderPos,
                                        float minSliderPos, float maxSliderPos, juce::Slider::SliderStyle style,
                                        juce::Slider& slider)
{
    // Bars (used for the Range setting) are drawn as text only.
    if (style == juce::Slider::LinearBar || style == juce::Slider::LinearBarVertical)
        return;

    if (style != juce::Slider::LinearVertical)
    {
        LookAndFeel_V4::drawLinearSlider(g, x, y, width, height, sliderPos, minSliderPos, maxSliderPos, style, slider);
        return;
    }

    const auto cx = static_cast<float>(x) + static_cast<float>(width) * 0.5f;
    // The track spans the area JUCE gives us (already inset by the thumb radius).
    const auto top = static_cast<float>(y);
    const auto bottom = static_cast<float>(y + height);
    const auto zeroPos =
        static_cast<float>(slider.getPositionOfValue(juce::jlimit(slider.getMinimum(), slider.getMaximum(), 0.0)));

    // Scale ticks: ends, 0 dB (longer)
    g.setColour(border);
    for (auto ty : {top, bottom})
        g.fillRect(juce::Rectangle<float>(cx - 22.0f, ty - 0.75f, 44.0f, 1.5f));
    g.setColour(bodyEdge);
    g.fillRect(juce::Rectangle<float>(cx - 30.0f, zeroPos - 1.0f, 60.0f, 2.0f));

    // Track
    const auto trackWidth = kRingStroke + 1.0f;
    g.setColour(ringTrack);
    g.fillRoundedRectangle(juce::Rectangle<float>(cx - trackWidth * 0.5f, top, trackWidth, bottom - top), 3.0f);

    // Bipolar fill, from 0 dB to the value
    if (std::abs(sliderPos - zeroPos) > 0.5f)
    {
        g.setColour(amber);
        g.fillRoundedRectangle(juce::Rectangle<float>(cx - trackWidth * 0.5f, juce::jmin(sliderPos, zeroPos),
                                                      trackWidth, std::abs(sliderPos - zeroPos)),
                               3.0f);
    }

    // Cap
    const auto cap = juce::Rectangle<float>(56.0f, 28.0f).withCentre({cx, sliderPos});
    juce::ColourGradient grad(bodyLight, cap.getX(), cap.getY(), bodyDark, cap.getX(), cap.getBottom(), false);
    g.setGradientFill(grad);
    g.fillRoundedRectangle(cap, 6.0f);
    g.setColour(bodyEdge);
    g.drawRoundedRectangle(cap.reduced(0.75f), 6.0f, 1.5f);

    // Pointer line on the cap
    g.setColour(amber);
    g.fillRoundedRectangle(juce::Rectangle<float>(34.0f, 4.0f).withCentre(cap.getCentre()), 2.0f);
}

// --- Slider layout and value box --------------------------------------------------

juce::Slider::SliderLayout AmberLookAndFeel::getSliderLayout(juce::Slider& slider)
{
    auto layout = LookAndFeel_V4::getSliderLayout(slider);

    // Gap between the control and the value box below it.
    if (slider.getTextBoxPosition() == juce::Slider::TextBoxBelow)
        layout.sliderBounds.removeFromBottom(12);

    return layout;
}

juce::Label* AmberLookAndFeel::createSliderTextBox(juce::Slider& slider)
{
    auto* label = LookAndFeel_V4::createSliderTextBox(slider);
    const auto isBar = slider.getSliderStyle() == juce::Slider::LinearBar ||
                       slider.getSliderStyle() == juce::Slider::LinearBarVertical;

    if (isBar)
    {
        // Setting row: plain right-aligned value.
        label->setFont(monoFont(15.0f));
        label->setJustificationType(juce::Justification::centredRight);
        label->setColour(juce::Label::textColourId, textLabel);
        label->setColour(juce::Label::backgroundColourId, juce::Colours::transparentBlack);
        label->setColour(juce::Label::outlineColourId, juce::Colours::transparentBlack);
        label->setBorderSize(juce::BorderSize<int>(0));
    }
    else
    {
        // Gain value box.
        label->setFont(monoFont(24.0f));
        label->setJustificationType(juce::Justification::centred);
        label->getProperties().set(kValueBoxProp, true);
    }
    return label;
}

void AmberLookAndFeel::drawLabel(juce::Graphics& g, juce::Label& label)
{
    if (!label.getProperties().contains(kValueBoxProp))
    {
        LookAndFeel_V4::drawLabel(g, label);
        return;
    }

    const auto r = label.getLocalBounds().toFloat().reduced(0.75f);
    g.setColour(boxFill);
    g.fillRoundedRectangle(r, 6.0f);
    g.setColour(label.isBeingEdited() ? amber : boxEdge);
    g.drawRoundedRectangle(r, 6.0f, 1.5f);

    if (!label.isBeingEdited())
    {
        g.setColour(textMain);
        g.setFont(label.getFont());
        g.drawFittedText(label.getText(), label.getLocalBounds().reduced(6, 2), juce::Justification::centred, 1);
    }
}

// --- Phase toggle ---------------------------------------------------------------

void AmberLookAndFeel::drawToggleButton(juce::Graphics& g, juce::ToggleButton& button, bool highlighted, bool)
{
    const auto r = button.getLocalBounds().toFloat().reduced(0.75f);
    const auto on = button.getToggleState();

    g.setColour(on ? amber : boxFill.withAlpha(0.6f));
    g.fillRoundedRectangle(r, 6.0f);
    g.setColour(on ? amber : (highlighted ? textDim : boxEdge));
    g.drawRoundedRectangle(r, 6.0f, 1.5f);

    g.setColour(on ? card : amber);
    g.setFont(monoFont(16.0f));
    g.drawText(button.getButtonText(), button.getLocalBounds(), juce::Justification::centred);
}

// --- Combo boxes as text -----------------------------------------------------------

void AmberLookAndFeel::drawComboBox(juce::Graphics&, int, int, bool, int, int, int, int, juce::ComboBox&) {}

juce::Font AmberLookAndFeel::getComboBoxFont(juce::ComboBox&)
{
    return monoFont(15.0f);
}

void AmberLookAndFeel::positionComboBoxText(juce::ComboBox& box, juce::Label& label)
{
    label.setBounds(box.getLocalBounds());
    label.setFont(getComboBoxFont(box));
    label.setJustificationType(juce::Justification::centredRight);
    label.setBorderSize(juce::BorderSize<int>(0));
}

juce::Font AmberLookAndFeel::getPopupMenuFont()
{
    return monoFont(15.0f);
}
