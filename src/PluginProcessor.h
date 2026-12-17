#pragma once

#include <array>
#include <atomic>
#include <juce_audio_processors/juce_audio_processors.h>

/**
    Audio processor of the Trim plug-in.

    Host parameters (automatable):
      - "gain"   : gain in dB, 0.001 dB resolution, host range +/- kMaxRangeDb
      - "invert" : phase (polarity) inversion

    Configuration (saved in the project, not automatable):
      - view style: knob or fader
      - skin: classic or amber
      - range: the control spans +/- range dB (default 24, 1..kMaxRangeDb)
*/
class TrimAudioProcessor final : public juce::AudioProcessor
{
  public:
    enum class ViewStyle
    {
        knob = 0,
        fader = 1
    };

    enum class Skin
    {
        classic = 0,
        amber = 1
    };

    static constexpr float kMaxRangeDb = 48.0f;
    static constexpr float kMinRangeDb = 1.0f;
    static constexpr float kDefaultRangeDb = 24.0f;
    static constexpr float kGainStepDb = 0.001f;

    static constexpr float kMinUiScale = 0.75f;
    static constexpr float kMaxUiScale = 3.0f;

    TrimAudioProcessor();
    ~TrimAudioProcessor() override = default;

    // Lifecycle
    void prepareToPlay(double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;
    bool isBusesLayoutSupported(const BusesLayout& layouts) const override;

    // Real-time audio callbacks: no allocations, no locks, no I/O in here.
    // Both 32-bit and 64-bit float processing are supported natively: the host
    // (e.g. Cubase with "Processing Precision: 64 bit float") picks the path.
    bool supportsDoublePrecisionProcessing() const override { return true; }
    void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    void processBlock(juce::AudioBuffer<double>&, juce::MidiBuffer&) override;

    // Editor
    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    // Plug-in description
    const juce::String getName() const override { return JucePlugin_Name; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }

    // Programs (not used)
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram(int) override {}
    const juce::String getProgramName(int) override { return {}; }
    void changeProgramName(int, const juce::String&) override {}

    // State, saved in the Cubase project
    void getStateInformation(juce::MemoryBlock& destData) override;
    void setStateInformation(const void* data, int sizeInBytes) override;

    // Configuration (message thread)
    ViewStyle getViewStyle() const { return static_cast<ViewStyle>(viewStyle.load()); }
    void setViewStyle(ViewStyle style) { viewStyle.store(static_cast<int>(style)); }
    Skin getSkin() const { return static_cast<Skin>(skin.load()); }
    void setSkin(Skin newSkin) { skin.store(static_cast<int>(newSkin)); }
    float getRangeDb() const { return rangeDb.load(); }
    void setRangeDb(float newRangeDb); // also clamps the current gain into the new range
    float getUiScale() const { return uiScale.load(); }
    void setUiScale(float scale) { uiScale.store(juce::jlimit(kMinUiScale, kMaxUiScale, scale)); }

    juce::AudioProcessorValueTreeState parameters;

    static juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();

    static constexpr const char* kGainId = "gain";
    static constexpr const char* kInvertId = "invert";

  private:
    std::atomic<float>* gainDb = nullptr;
    std::atomic<float>* invert = nullptr;

    std::atomic<float> rangeDb{kDefaultRangeDb};
    std::atomic<int> viewStyle{static_cast<int>(ViewStyle::knob)};
    std::atomic<int> skin{static_cast<int>(Skin::classic)};
    std::atomic<float> uiScale{1.0f}; // size of the plug-in window, relative to the base size

    // Gain (always > 0), smoothed linearly in dB (multiplicative ramp).
    // Computed in double precision for both processing paths.
    juce::SmoothedValue<double, juce::ValueSmoothingTypes::Multiplicative> smoothedGain;

    // Polarity, per channel: switched at the next zero crossing of the input,
    // with a short ramp as fallback when no crossing arrives in time.
    struct PolarityState
    {
        double sign = 1.0;      // current polarity: +1 or -1
        double prevInput = 0.0; // previous input sample, for zero-crossing detection
        int waited = 0;         // samples waited for a zero crossing
        int rampPos = -1;       // >= 0 while the fallback ramp is running
    };
    std::array<PolarityState, 2> polarity{};
    int zeroCrossTimeoutSamples = 2400;
    int fallbackRampSamples = 240;

    double computeTargetGain() const;
    double targetSign() const { return invert->load() >= 0.5f ? -1.0 : 1.0; }
    double nextPolarityFactor(PolarityState&, double input, double target) const;

    // Shared implementation of the float and double callbacks.
    template <typename SampleType> void processSamples(juce::AudioBuffer<SampleType>&);

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(TrimAudioProcessor)
};
