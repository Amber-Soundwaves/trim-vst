#include "PluginEditor.h"

namespace
{
const juce::Colour kBackground{0xff1e1f24};
const juce::Colour kAccent{0xff4fb3ff};
} // namespace

TrimPanel::TrimPanel(TrimAudioProcessor& p) : processor(p)
{
    // --- Gain control ---------------------------------------------------------
    gainSlider.setColour(juce::Slider::rotarySliderFillColourId, kAccent);
    gainSlider.setColour(juce::Slider::thumbColourId, kAccent);
    gainSlider.setColour(juce::Slider::trackColourId, kAccent.withAlpha(0.6f));
    gainSlider.setDoubleClickReturnValue(true, 0.0); // double click: back to 0 dB
    gainSlider.setScrollWheelEnabled(true);
    // Shift + drag: fine adjustment.
    gainSlider.setVelocityModeParameters(0.05, 1, 0.0, true, juce::ModifierKeys::shiftModifier);
    addAndMakeVisible(gainSlider);

    gainAttachment = std::make_unique<SliderAttachment>(processor.parameters, TrimAudioProcessor::kGainId, gainSlider);

    // Text box: 3 decimals, editable (click and type a value, e.g. -3.125).
    gainSlider.textFromValueFunction = [](double v) { return juce::String(v, 3) + " dB"; };
    gainSlider.valueFromTextFunction = [](const juce::String& t)
    { return t.retainCharacters("-+.,0123456789").replaceCharacter(',', '.').getDoubleValue(); };

    // --- Phase invert ---------------------------------------------------------
    invertButton.setColour(juce::ToggleButton::tickColourId, kAccent);
    addAndMakeVisible(invertButton);
    invertAttachment =
        std::make_unique<ButtonAttachment>(processor.parameters, TrimAudioProcessor::kInvertId, invertButton);

    // --- Configuration --------------------------------------------------------
    viewBox.addItem("Knob", 1);
    viewBox.addItem("Fader", 2);
    viewBox.onChange = [this]
    {
        const auto style =
            viewBox.getSelectedId() == 2 ? TrimAudioProcessor::ViewStyle::fader : TrimAudioProcessor::ViewStyle::knob;
        processor.setViewStyle(style);
        applyViewStyle(style);
    };

    rangeSlider.setSliderStyle(juce::Slider::IncDecButtons);
    rangeSlider.setTextBoxStyle(juce::Slider::TextBoxLeft, false, 50, 24);
    rangeSlider.setRange(TrimAudioProcessor::kMinRangeDb, TrimAudioProcessor::kMaxRangeDb, 1.0);
    rangeSlider.onValueChange = [this]
    {
        const auto r = static_cast<float>(rangeSlider.getValue());
        processor.setRangeDb(r);
        applyRange(r);
    };

    for (auto* l : {&viewLabel, &rangeLabel})
    {
        l->setColour(juce::Label::textColourId, juce::Colours::white.withAlpha(0.7f));
        l->setJustificationType(juce::Justification::centredLeft);
        addAndMakeVisible(*l);
    }
    addAndMakeVisible(viewBox);
    addAndMakeVisible(rangeSlider);

    // --- Initial state --------------------------------------------------------
    applyViewStyle(processor.getViewStyle());
    applyRange(processor.getRangeDb());

    setSize(kBaseWidth, kBaseHeight);
    startTimerHz(10);
}

TrimPanel::~TrimPanel()
{
    stopTimer();
}

void TrimPanel::applyViewStyle(TrimAudioProcessor::ViewStyle style)
{
    shownStyle = style;
    const auto isFader = style == TrimAudioProcessor::ViewStyle::fader;

    gainSlider.setSliderStyle(isFader ? juce::Slider::LinearVertical : juce::Slider::RotaryHorizontalVerticalDrag);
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
    if (processor.getViewStyle() != shownStyle)
        applyViewStyle(processor.getViewStyle());
    if (!juce::exactlyEqual(processor.getRangeDb(), shownRange))
        applyRange(processor.getRangeDb());
}

void TrimPanel::paint(juce::Graphics& g)
{
    g.fillAll(kBackground);

    auto area = getLocalBounds().reduced(16);

    g.setColour(juce::Colours::white);
    g.setFont(juce::FontOptions(24.0f, juce::Font::bold));
    g.drawText("Trim", area.removeFromTop(32), juce::Justification::centredLeft);

    // Separator above the configuration row.
    g.setColour(juce::Colours::white.withAlpha(0.12f));
    g.fillRect(16, getHeight() - 104, getWidth() - 32, 1);

    const juce::String build =
        juce::String("v") + TRIM_VERSION_STRING + "  |  build " + TRIM_GIT_SHA + "  |  " + TRIM_BUILD_DATE;
    g.setColour(juce::Colours::white.withAlpha(0.4f));
    g.setFont(juce::FontOptions(11.0f));
    g.drawText(build, area.removeFromBottom(16), juce::Justification::centredLeft);
}

void TrimPanel::resized()
{
    auto area = getLocalBounds().reduced(16);
    area.removeFromTop(36);    // title
    area.removeFromBottom(20); // build line

    // Configuration rows (bottom).
    auto rangeRow = area.removeFromBottom(28);
    area.removeFromBottom(6);
    auto viewRow = area.removeFromBottom(28);
    area.removeFromBottom(16);

    viewLabel.setBounds(viewRow.removeFromLeft(110));
    viewBox.setBounds(viewRow.removeFromLeft(120));
    rangeLabel.setBounds(rangeRow.removeFromLeft(110));
    rangeSlider.setBounds(rangeRow.removeFromLeft(120));

    // Phase invert.
    invertButton.setBounds(area.removeFromBottom(28).withSizeKeepingCentre(140, 28));
    area.removeFromBottom(8);

    // Gain control.
    if (shownStyle == TrimAudioProcessor::ViewStyle::fader)
        gainSlider.setBounds(area.withSizeKeepingCentre(120, area.getHeight()));
    else
        gainSlider.setBounds(area.withSizeKeepingCentre(200, juce::jmin(area.getHeight(), 210)));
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
    g.fillAll(kBackground);
}

void TrimAudioProcessorEditor::resized()
{
    if (getWidth() <= 0)
        return;

    const auto scale = static_cast<float>(getWidth()) / static_cast<float>(TrimPanel::kBaseWidth);
    panel.setTransform(juce::AffineTransform::scale(scale));
    processor.setUiScale(scale);
}
