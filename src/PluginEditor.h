#pragma once

#include "AmberLookAndFeel.h"
#include "PluginProcessor.h"
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_gui_basics/juce_gui_basics.h>

/**
    Content of the plug-in window, laid out at a fixed base size
    (kBaseWidth x kBaseHeight): gain control (knob or fader), phase invert
    switch, configuration rows (view, range, skin) and build information.

    The same controls are used by both skins; a skin changes the look-and-feel,
    the layout and the panel background.
*/
class TrimPanel final : public juce::Component, private juce::Timer
{
  public:
    static constexpr int kBaseWidth = 300;
    static constexpr int kBaseHeight = 480;

    explicit TrimPanel(TrimAudioProcessor&);
    ~TrimPanel() override;

    void paint(juce::Graphics&) override;
    void resized() override;

    juce::Colour backgroundColour() const;

  private:
    using SliderAttachment = juce::AudioProcessorValueTreeState::SliderAttachment;
    using ButtonAttachment = juce::AudioProcessorValueTreeState::ButtonAttachment;
    using Skin = TrimAudioProcessor::Skin;
    using ViewStyle = TrimAudioProcessor::ViewStyle;

    TrimAudioProcessor& processor;
    AmberLookAndFeel amberLookAndFeel;

    juce::Slider gainSlider;
    juce::ToggleButton invertButton;

    juce::Label phaseLabel{{}, "Phase"};
    juce::Label viewLabel;
    juce::ComboBox viewBox;
    juce::Label rangeLabel;
    juce::Slider rangeSlider;
    juce::Label skinLabel{{}, "Skin"};
    juce::ComboBox skinBox;

    std::unique_ptr<SliderAttachment> gainAttachment;
    std::unique_ptr<ButtonAttachment> invertAttachment;

    Skin shownSkin{};
    ViewStyle shownStyle{};
    float shownRange = 0.0f;

    bool isAmber() const { return shownSkin == Skin::amber; }

    void applySkin(Skin);
    void applyViewStyle(ViewStyle);
    void applyRange(float rangeDb);
    void layoutClassic();
    void layoutAmber();
    void timerCallback() override; // picks up changes made by the host (e.g. project reload)

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(TrimPanel)
};

/**
    Plug-in window. Resizable by dragging the bottom-right corner: the whole
    panel is scaled uniformly (fixed aspect ratio), so controls and text grow
    and shrink together. The size is saved with the project.
*/
class TrimAudioProcessorEditor final : public juce::AudioProcessorEditor
{
  public:
    explicit TrimAudioProcessorEditor(TrimAudioProcessor&);
    ~TrimAudioProcessorEditor() override = default;

    void paint(juce::Graphics&) override;
    void resized() override;

  private:
    TrimAudioProcessor& processor;
    TrimPanel panel;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(TrimAudioProcessorEditor)
};
