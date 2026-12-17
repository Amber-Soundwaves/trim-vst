#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

/**
    "Amber" skin: warm dark panel, amber accents, monospaced values.

    Draws the gain control as a knob (ring with bipolar amber arc, dot on the
    value, dark body with amber pointer) or as a fader (same elements on a
    vertical track), a framed value box, a framed toggle for phase, and the
    configuration controls as plain right-aligned text.
*/
class AmberLookAndFeel final : public juce::LookAndFeel_V4
{
  public:
    // Palette
    static const juce::Colour outer;     // window background
    static const juce::Colour card;      // panel
    static const juce::Colour border;    // panel border, separators
    static const juce::Colour amber;     // accent
    static const juce::Colour ringTrack; // inactive ring / fader track
    static const juce::Colour bodyLight; // knob / fader cap gradient
    static const juce::Colour bodyDark;
    static const juce::Colour bodyEdge;  // knob / fader cap outline
    static const juce::Colour textMain;  // values
    static const juce::Colour textLabel; // row labels
    static const juce::Colour textDim;   // title, footer
    static const juce::Colour boxFill;   // value box
    static const juce::Colour boxEdge;

    AmberLookAndFeel();

    static juce::Font monoFont(float height);
    static juce::Font titleFont(float height);

    // Sliders
    void drawRotarySlider(juce::Graphics&, int x, int y, int width, int height, float sliderPos, float startAngle,
                          float endAngle, juce::Slider&) override;
    void drawLinearSlider(juce::Graphics&, int x, int y, int width, int height, float sliderPos, float minSliderPos,
                          float maxSliderPos, juce::Slider::SliderStyle, juce::Slider&) override;
    int getSliderThumbRadius(juce::Slider&) override;
    juce::Slider::SliderLayout getSliderLayout(juce::Slider&) override;
    juce::Label* createSliderTextBox(juce::Slider&) override;

    // Labels (value box)
    void drawLabel(juce::Graphics&, juce::Label&) override;

    // Toggle (phase)
    void drawToggleButton(juce::Graphics&, juce::ToggleButton&, bool highlighted, bool down) override;

    // Combo boxes as plain text
    void drawComboBox(juce::Graphics&, int width, int height, bool isButtonDown, int buttonX, int buttonY, int buttonW,
                      int buttonH, juce::ComboBox&) override;
    juce::Font getComboBoxFont(juce::ComboBox&) override;
    void positionComboBoxText(juce::ComboBox&, juce::Label&) override;
    juce::Font getPopupMenuFont() override;

  private:
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(AmberLookAndFeel)
};
