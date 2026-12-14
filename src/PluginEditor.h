#pragma once

#include "PluginProcessor.h"
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_gui_basics/juce_gui_basics.h>

/**
    Content of the plug-in window, laid out at a fixed base size
    (kBaseWidth x kBaseHeight): gain control (knob or fader), phase invert
    switch, configuration row (view style, range) and build information.
*/
class TrimPanel final : public juce::Component, private juce::Timer
{
  public:
    static constexpr int kBaseWidth = 300;
    static constexpr int kBaseHeight = 420;

    explicit TrimPanel(TrimAudioProcessor&);
    ~TrimPanel() override;

    void paint(juce::Graphics&) override;
    void resized() override;

  private:
    using SliderAttachment = juce::AudioProcessorValueTreeState::SliderAttachment;
    using ButtonAttachment = juce::AudioProcessorValueTreeState::ButtonAttachment;

    TrimAudioProcessor& processor;

    juce::Slider gainSlider;
    juce::ToggleButton invertButton{juce::String::fromUTF8("\xc3\x98  Invert phase")};

    juce::Label viewLabel{{}, "View"};
    juce::ComboBox viewBox;
    juce::Label rangeLabel{{}, juce::String::fromUTF8("Range \xc2\xb1 dB")};
    juce::Slider rangeSlider;

    std::unique_ptr<SliderAttachment> gainAttachment;
    std::unique_ptr<ButtonAttachment> invertAttachment;

    TrimAudioProcessor::ViewStyle shownStyle{};
    float shownRange = 0.0f;

    void applyViewStyle(TrimAudioProcessor::ViewStyle);
    void applyRange(float rangeDb);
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
