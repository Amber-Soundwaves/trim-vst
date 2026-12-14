#pragma once

#include "PluginProcessor.h"
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_gui_basics/juce_gui_basics.h>

/**
    Plug-in window: gain control (knob or fader), phase invert switch and the
    configuration row (view style, range). The bottom line shows version and
    build commit, to check which build Cubase has loaded.
*/
class TrimAudioProcessorEditor final : public juce::AudioProcessorEditor, private juce::Timer
{
  public:
    explicit TrimAudioProcessorEditor(TrimAudioProcessor&);
    ~TrimAudioProcessorEditor() override;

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

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(TrimAudioProcessorEditor)
};
