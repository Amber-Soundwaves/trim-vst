#include "PluginEditor.h"

namespace
{
// Classic skin
const juce::Colour kClassicBackground{0xff1e1f24};
const juce::Colour kClassicAccent{0xff4fb3ff};
const juce::Colour kClassicLabel = juce::Colours::white.withAlpha(0.7f);

// Amber skin geometry (base coordinates)
const juce::Rectangle<float> kAmberCard{10.0f, 10.0f, 280.0f, 460.0f};
constexpr int kAmberPadX = 34;

juce::String formatGain(double v)
{
    return juce::String::formatted("%+.3f dB", std::abs(v) < 0.0005 ? 0.0 : v);
}

double parseNumber(const juce::String& t)
{
    return t.retainCharacters("-+.,0123456789").replaceCharacter(',', '.').getDoubleValue();
}

juce::String buildInfo()
{
    return juce::String("v") + TRIM_VERSION_STRING + "  " + TRIM_GIT_SHA;
}
} // namespace

TrimPanel::TrimPanel(TrimAudioProcessor& p) : processor(p)
{
    // --- Gain control ---------------------------------------------------------
    gainSlider.setColour(juce::Slider::rotarySliderFillColourId, kClassicAccent);
    gainSlider.setColour(juce::Slider::thumbColourId, kClassicAccent);
    gainSlider.setColour(juce::Slider::trackColourId, kClassicAccent.withAlpha(0.6f));
    gainSlider.setDoubleClickReturnValue(true, 0.0); // double click: back to 0 dB
    gainSlider.setScrollWheelEnabled(true);
    // Shift + drag: fine adjustment.
    gainSlider.setVelocityModeParameters(0.05, 1, 0.0, true, juce::ModifierKeys::shiftModifier);
    addAndMakeVisible(gainSlider);

    gainAttachment = std::make_unique<SliderAttachment>(processor.parameters, TrimAudioProcessor::kGainId, gainSlider);

    // Text box: sign and 3 decimals, editable (click and type a value, e.g. -3.125).
    gainSlider.textFromValueFunction = formatGain;
    gainSlider.valueFromTextFunction = parseNumber;

    // --- Phase invert ---------------------------------------------------------
    invertButton.setColour(juce::ToggleButton::tickColourId, kClassicAccent);
    addAndMakeVisible(invertButton);
    invertAttachment =
        std::make_unique<ButtonAttachment>(processor.parameters, TrimAudioProcessor::kInvertId, invertButton);

    // --- Configuration --------------------------------------------------------
    viewBox.addItem("Knob", 1);
    viewBox.addItem("Fader", 2);
    viewBox.onChange = [this]
    {
        const auto style = viewBox.getSelectedId() == 2 ? ViewStyle::fader : ViewStyle::knob;
        processor.setViewStyle(style);
        applyViewStyle(style);
    };

    rangeSlider.setRange(TrimAudioProcessor::kMinRangeDb, TrimAudioProcessor::kMaxRangeDb, 1.0);
    rangeSlider.valueFromTextFunction = parseNumber;
    rangeSlider.onValueChange = [this]
    {
        const auto r = static_cast<float>(rangeSlider.getValue());
        processor.setRangeDb(r);
        applyRange(r);
    };

    skinBox.addItem("Classic", 1);
    skinBox.addItem("Amber", 2);
    skinBox.onChange = [this]
    {
        const auto skin = skinBox.getSelectedId() == 2 ? Skin::amber : Skin::classic;
        processor.setSkin(skin);
        applySkin(skin);
    };

    for (auto* l : {&phaseLabel, &viewLabel, &rangeLabel, &skinLabel})
    {
        l->setJustificationType(juce::Justification::centredLeft);
        addAndMakeVisible(*l);
    }
    addAndMakeVisible(viewBox);
    addAndMakeVisible(rangeSlider);
    addAndMakeVisible(skinBox);

    // --- Initial state --------------------------------------------------------
    shownStyle = processor.getViewStyle();
    applyRange(processor.getRangeDb());
    setSize(kBaseWidth, kBaseHeight);
    applySkin(processor.getSkin()); // also applies the view style and the layout

    startTimerHz(10);
}

TrimPanel::~TrimPanel()
{
    stopTimer();
    setLookAndFeel(nullptr);
}

juce::Colour TrimPanel::backgroundColour() const
{
    return isAmber() ? AmberLookAndFeel::outer : kClassicBackground;
}

void TrimPanel::applySkin(Skin skin)
{
    shownSkin = skin;
    const auto amber = isAmber();

    setLookAndFeel(amber ? &amberLookAndFeel : nullptr);

    // Texts
    invertButton.setButtonText(amber ? juce::String::fromUTF8("\xc3\x98")
                                     : juce::String::fromUTF8("\xc3\x98  Invert phase"));
    viewLabel.setText("View", juce::dontSendNotification);
    rangeLabel.setText(amber ? juce::String("Range") : juce::String::fromUTF8("Range \xc2\xb1 dB"),
                       juce::dontSendNotification);
    phaseLabel.setVisible(amber);

    // Row labels
    for (auto* l : {&phaseLabel, &viewLabel, &rangeLabel, &skinLabel})
    {
        l->setColour(juce::Label::textColourId, amber ? AmberLookAndFeel::textLabel : kClassicLabel);
        l->setFont(amber ? AmberLookAndFeel::monoFont(15.0f) : juce::Font(juce::FontOptions(15.0f)));
    }

    // Range setting: number with +/- buttons (classic) or draggable text "± 24 dB" (amber)
    if (amber)
    {
        rangeSlider.setSliderStyle(juce::Slider::LinearBar);
        rangeSlider.textFromValueFunction = [](double v)
        { return juce::String::fromUTF8("\xc2\xb1 ") + juce::String(juce::roundToInt(v)) + " dB"; };
    }
    else
    {
        rangeSlider.setSliderStyle(juce::Slider::IncDecButtons);
        rangeSlider.setTextBoxStyle(juce::Slider::TextBoxLeft, false, 50, 24);
        rangeSlider.textFromValueFunction = [](double v) { return juce::String(juce::roundToInt(v)); };
    }
    rangeSlider.updateText();

    skinBox.setSelectedId(amber ? 2 : 1, juce::dontSendNotification);
    for (auto* box : {&viewBox, &skinBox})
        box->setJustificationType(amber ? juce::Justification::centredRight : juce::Justification::centredLeft);

    applyViewStyle(shownStyle); // text box size depends on the skin; also lays out
    repaint();
    if (auto* parent = getParentComponent())
        parent->repaint();
}

void TrimPanel::applyViewStyle(ViewStyle style)
{
    shownStyle = style;
    const auto isFader = style == ViewStyle::fader;

    gainSlider.setSliderStyle(isFader ? juce::Slider::LinearVertical : juce::Slider::RotaryHorizontalVerticalDrag);
    if (isAmber())
        gainSlider.setTextBoxStyle(juce::Slider::TextBoxBelow, false, 160, 42);
    else
        gainSlider.setTextBoxStyle(juce::Slider::TextBoxBelow, false, 110, 24);

    viewBox.setSelectedId(isFader ? 2 : 1, juce::dontSendNotification);
    resized();
}

void TrimPanel::applyRange(float rangeDb)
{
    shownRange = rangeDb;
    gainSlider.setRange(-rangeDb, rangeDb, TrimAudioProcessor::kGainStepDb);
    rangeSlider.setValue(rangeDb, juce::dontSendNotification);
    // Re-read the parameter: setRange may have clamped the shown value.
    if (auto* p = processor.parameters.getParameter(TrimAudioProcessor::kGainId))
        gainSlider.setValue(p->convertFrom0to1(p->getValue()), juce::dontSendNotification);
}

void TrimPanel::timerCallback()
{
    if (processor.getSkin() != shownSkin)
        applySkin(processor.getSkin());
    if (processor.getViewStyle() != shownStyle)
        applyViewStyle(processor.getViewStyle());
    if (!juce::exactlyEqual(processor.getRangeDb(), shownRange))
        applyRange(processor.getRangeDb());
}

// --- Painting -------------------------------------------------------------------

void TrimPanel::paint(juce::Graphics& g)
{
    if (isAmber())
    {
        g.fillAll(AmberLookAndFeel::outer);

        // Card
        g.setColour(AmberLookAndFeel::card);
        g.fillRoundedRectangle(kAmberCard, 14.0f);
        g.setColour(AmberLookAndFeel::border);
        g.drawRoundedRectangle(kAmberCard.reduced(0.75f), 14.0f, 1.5f);

        // Title
        g.setColour(AmberLookAndFeel::textLabel);
        g.setFont(AmberLookAndFeel::titleFont(16.0f));
        g.drawText("TRIM", juce::Rectangle<int>(0, 26, getWidth(), 24), juce::Justification::centred);

        // Separator and footer
        g.setColour(AmberLookAndFeel::border);
        g.fillRect(juce::Rectangle<float>(kAmberPadX, 436.0f, static_cast<float>(getWidth() - 2 * kAmberPadX), 1.0f));
        g.setColour(AmberLookAndFeel::textDim);
        g.setFont(AmberLookAndFeel::monoFont(11.0f));
        g.drawText(juce::String("Amber Soundwaves  ") + juce::String::fromUTF8("\xc2\xb7") + "  " + buildInfo(),
                   juce::Rectangle<int>(0, 442, getWidth(), 20), juce::Justification::centred);
        return;
    }

    g.fillAll(kClassicBackground);

    auto area = getLocalBounds().reduced(16);

    g.setColour(juce::Colours::white);
    g.setFont(juce::FontOptions(24.0f, juce::Font::bold));
    g.drawText("Trim", area.removeFromTop(32), juce::Justification::centredLeft);

    // Separator above the configuration rows.
    g.setColour(juce::Colours::white.withAlpha(0.12f));
    g.fillRect(16, getHeight() - 140, getWidth() - 32, 1);

    const juce::String build = buildInfo() + "  |  " + TRIM_BUILD_DATE;
    g.setColour(juce::Colours::white.withAlpha(0.4f));
    g.setFont(juce::FontOptions(11.0f));
    g.drawText(build, area.removeFromBottom(16), juce::Justification::centredLeft);
}

// --- Layout -----------------------------------------------------------------------

void TrimPanel::resized()
{
    if (isAmber())
        layoutAmber();
    else
        layoutClassic();
}

void TrimPanel::layoutClassic()
{
    auto area = getLocalBounds().reduced(16);
    area.removeFromTop(36);    // title
    area.removeFromBottom(20); // build line

    // Configuration rows (bottom).
    auto skinRow = area.removeFromBottom(28);
    area.removeFromBottom(6);
    auto rangeRow = area.removeFromBottom(28);
    area.removeFromBottom(6);
    auto viewRow = area.removeFromBottom(28);
    area.removeFromBottom(16);

    viewLabel.setBounds(viewRow.removeFromLeft(110));
    viewBox.setBounds(viewRow.removeFromLeft(120));
    rangeLabel.setBounds(rangeRow.removeFromLeft(110));
    rangeSlider.setBounds(rangeRow.removeFromLeft(120));
    skinLabel.setBounds(skinRow.removeFromLeft(110));
    skinBox.setBounds(skinRow.removeFromLeft(120));

    // Phase invert.
    invertButton.setBounds(area.removeFromBottom(28).withSizeKeepingCentre(140, 28));
    area.removeFromBottom(8);

    // Gain control.
    if (shownStyle == ViewStyle::fader)
        gainSlider.setBounds(area.withSizeKeepingCentre(120, area.getHeight()));
    else
        gainSlider.setBounds(area.withSizeKeepingCentre(200, juce::jmin(area.getHeight(), 230)));
}

void TrimPanel::layoutAmber()
{
    // Gain control and value box: 180 px of control + 12 px gap + 42 px box.
    gainSlider.setBounds(juce::Rectangle<int>(0, 58, getWidth(), 234).withSizeKeepingCentre(190, 234));

    // Rows: label on the left, value on the right.
    constexpr int rowH = 30;
    constexpr int rowGap = 4;
    const auto rowWidth = getWidth() - 2 * kAmberPadX;
    auto row = [&](int index)
    { return juce::Rectangle<int>(kAmberPadX, 302 + index * (rowH + rowGap), rowWidth, rowH); };

    auto r0 = row(0);
    phaseLabel.setBounds(r0.removeFromLeft(100));
    invertButton.setBounds(r0.removeFromRight(54).withSizeKeepingCentre(54, 30));

    auto r1 = row(1);
    viewLabel.setBounds(r1.removeFromLeft(100));
    viewBox.setBounds(r1.removeFromRight(130));

    auto r2 = row(2);
    rangeLabel.setBounds(r2.removeFromLeft(100));
    rangeSlider.setBounds(r2.removeFromRight(130));

    auto r3 = row(3);
    skinLabel.setBounds(r3.removeFromLeft(100));
    skinBox.setBounds(r3.removeFromRight(130));
}

// --- Window -------------------------------------------------------------------

TrimAudioProcessorEditor::TrimAudioProcessorEditor(TrimAudioProcessor& p)
    : AudioProcessorEditor(&p), processor(p), panel(p)
{
    // Read the saved size first: setResizeLimits() below may resize the window
    // (and call resized(), which stores the scale) before setSize().
    const auto savedScale = processor.getUiScale();

    addAndMakeVisible(panel);

    constexpr double baseW = TrimPanel::kBaseWidth;
    constexpr double baseH = TrimPanel::kBaseHeight;

    // Corner resizer, fixed aspect ratio, limits from the processor.
    setResizable(true, true);
    setResizeLimits(juce::roundToInt(baseW * TrimAudioProcessor::kMinUiScale),
                    juce::roundToInt(baseH * TrimAudioProcessor::kMinUiScale),
                    juce::roundToInt(baseW * TrimAudioProcessor::kMaxUiScale),
                    juce::roundToInt(baseH * TrimAudioProcessor::kMaxUiScale));
    if (auto* c = getConstrainer())
        c->setFixedAspectRatio(baseW / baseH);

    // Restore the size saved with the project.
    setSize(juce::roundToInt(baseW * savedScale), juce::roundToInt(baseH * savedScale));
}

void TrimAudioProcessorEditor::paint(juce::Graphics& g)
{
    g.fillAll(panel.backgroundColour());
}

void TrimAudioProcessorEditor::resized()
{
    if (getWidth() <= 0)
        return;

    const auto scale = static_cast<float>(getWidth()) / static_cast<float>(TrimPanel::kBaseWidth);
    panel.setTransform(juce::AffineTransform::scale(scale));
    processor.setUiScale(scale);
}
