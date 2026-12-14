#include "PluginProcessor.h"
#include "PluginEditor.h"

namespace
{
constexpr double kSmoothingSeconds = 0.02;        // 20 ms ramp on every gain change: no clicks
constexpr double kZeroCrossTimeoutSeconds = 0.05; // max wait for a zero crossing (covers a 20 Hz half period)
constexpr double kFallbackRampSeconds = 0.005;    // ramp through zero if no crossing arrives
constexpr float kSilenceThreshold = 1.0e-5f;      // -100 dBFS: treated as a zero crossing
const juce::Identifier kRangeProp{"rangeDb"};
const juce::Identifier kViewProp{"viewStyle"};
const juce::Identifier kUiScaleProp{"uiScale"};
} // namespace

TrimAudioProcessor::TrimAudioProcessor()
    : AudioProcessor(BusesProperties()
                         .withInput("Input", juce::AudioChannelSet::stereo(), true)
                         .withOutput("Output", juce::AudioChannelSet::stereo(), true)),
      parameters(*this, nullptr, "TrimState", createParameterLayout())
{
    gainDb = parameters.getRawParameterValue(kGainId);
    invert = parameters.getRawParameterValue(kInvertId);
}

juce::AudioProcessorValueTreeState::ParameterLayout TrimAudioProcessor::createParameterLayout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout layout;

    auto gainToText = [](float value, int) { return juce::String(value, 3) + " dB"; };
    auto textToGain = [](const juce::String& text)
    { return text.retainCharacters("-+.,0123456789").replaceCharacter(',', '.').getFloatValue(); };

    layout.add(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{kGainId, 1}, "Gain", juce::NormalisableRange<float>(-kMaxRangeDb, kMaxRangeDb, kGainStepDb),
        0.0f,
        juce::AudioParameterFloatAttributes()
            .withLabel("dB")
            .withStringFromValueFunction(gainToText)
            .withValueFromStringFunction(textToGain)));

    layout.add(std::make_unique<juce::AudioParameterBool>(juce::ParameterID{kInvertId, 1}, "Phase Invert", false));

    return layout;
}

float TrimAudioProcessor::computeTargetGain() const
{
    const auto range = rangeDb.load();
    const auto db = juce::jlimit(-range, range, gainDb->load());
    return juce::Decibels::decibelsToGain(db, -1000.0f);
}

void TrimAudioProcessor::prepareToPlay(double sampleRate, int)
{
    smoothedGain.reset(sampleRate, kSmoothingSeconds);
    smoothedGain.setCurrentAndTargetValue(computeTargetGain());

    zeroCrossTimeoutSamples = juce::jmax(1, juce::roundToInt(sampleRate * kZeroCrossTimeoutSeconds));
    fallbackRampSamples = juce::jmax(1, juce::roundToInt(sampleRate * kFallbackRampSeconds));

    for (auto& st : polarity)
        st = PolarityState{targetSign(), 0.0f, 0, -1};
}

float TrimAudioProcessor::nextPolarityFactor(PolarityState& st, float x, float target) const
{
    float factor = st.sign;

    if (st.rampPos >= 0)
    {
        // Fallback: linear ramp from sign to -sign.
        const auto t = static_cast<float>(st.rampPos) / static_cast<float>(fallbackRampSamples);
        factor = st.sign * (1.0f - 2.0f * t);
        if (++st.rampPos > fallbackRampSamples)
        {
            st.sign = -st.sign;
            st.rampPos = -1;
        }
    }
    else if (!juce::exactlyEqual(st.sign, target))
    {
        // Switch at the zero crossing: the samples before and after have opposite
        // signs, so after inverting the second one the output stays continuous.
        const auto crossing = (st.prevInput < 0.0f) != (x < 0.0f) || std::abs(x) < kSilenceThreshold;
        if (crossing)
        {
            st.sign = target;
            st.waited = 0;
            factor = st.sign;
        }
        else if (++st.waited >= zeroCrossTimeoutSamples)
        {
            st.waited = 0;
            st.rampPos = 0;
        }
    }
    else
    {
        st.waited = 0;
    }

    st.prevInput = x;
    return factor;
}

void TrimAudioProcessor::releaseResources() {}

bool TrimAudioProcessor::isBusesLayoutSupported(const BusesLayout& layouts) const
{
    const auto& mainOut = layouts.getMainOutputChannelSet();

    // Mono or stereo, same layout on input and output.
    if (mainOut != juce::AudioChannelSet::mono() && mainOut != juce::AudioChannelSet::stereo())
        return false;

    return mainOut == layouts.getMainInputChannelSet();
}

void TrimAudioProcessor::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;

    const auto numSamples = buffer.getNumSamples();
    const auto numChannels = getTotalNumInputChannels();

    // Clear any output channel without a corresponding input.
    for (auto ch = numChannels; ch < getTotalNumOutputChannels(); ++ch)
        buffer.clear(ch, 0, numSamples);

    const auto channelsToProcess = juce::jmin(numChannels, static_cast<int>(polarity.size()));
    const auto target = targetSign();
    smoothedGain.setTargetValue(computeTargetGain());

    bool polarityPending = false;
    for (int ch = 0; ch < channelsToProcess; ++ch)
        polarityPending |= !juce::exactlyEqual(polarity[(size_t)ch].sign, target) || polarity[(size_t)ch].rampPos >= 0;

    if (smoothedGain.isSmoothing() || polarityPending)
    {
        // Per-sample path: gain ramp and/or polarity switch in progress.
        auto* const* channels = buffer.getArrayOfWritePointers();
        for (int i = 0; i < numSamples; ++i)
        {
            const auto g = smoothedGain.getNextValue();
            for (int ch = 0; ch < channelsToProcess; ++ch)
            {
                const auto x = channels[ch][i];
                channels[ch][i] = x * g * nextPolarityFactor(polarity[(size_t)ch], x, target);
            }
        }
    }
    else
    {
        // Steady state: one multiplication per channel; untouched at 0 dB, no inversion.
        const auto g = smoothedGain.getTargetValue();
        for (int ch = 0; ch < channelsToProcess; ++ch)
        {
            auto& st = polarity[(size_t)ch];
            st.waited = 0;
            if (numSamples > 0)
                st.prevInput = buffer.getSample(ch, numSamples - 1);

            const auto factor = g * st.sign;
            if (!juce::exactlyEqual(factor, 1.0f))
                buffer.applyGain(ch, 0, numSamples, factor);
        }
    }
}

void TrimAudioProcessor::setRangeDb(float newRangeDb)
{
    const auto range = juce::jlimit(kMinRangeDb, kMaxRangeDb, newRangeDb);
    rangeDb.store(range);

    // Keep the gain parameter inside the new range, so host and UI agree.
    if (auto* p = parameters.getParameter(kGainId))
    {
        const auto current = gainDb->load();
        const auto clamped = juce::jlimit(-range, range, current);
        if (!juce::exactlyEqual(clamped, current))
            p->setValueNotifyingHost(p->convertTo0to1(clamped));
    }
}

juce::AudioProcessorEditor* TrimAudioProcessor::createEditor()
{
    return new TrimAudioProcessorEditor(*this);
}

void TrimAudioProcessor::getStateInformation(juce::MemoryBlock& destData)
{
    auto state = parameters.copyState();
    state.setProperty(kRangeProp, rangeDb.load(), nullptr);
    state.setProperty(kViewProp, viewStyle.load(), nullptr);
    state.setProperty(kUiScaleProp, uiScale.load(), nullptr);

    if (auto xml = state.createXml())
        copyXmlToBinary(*xml, destData);
}

void TrimAudioProcessor::setStateInformation(const void* data, int sizeInBytes)
{
    if (auto xml = getXmlFromBinary(data, sizeInBytes))
    {
        if (!xml->hasTagName(parameters.state.getType()))
            return;

        auto state = juce::ValueTree::fromXml(*xml);
        parameters.replaceState(state);

        rangeDb.store(
            juce::jlimit(kMinRangeDb, kMaxRangeDb, static_cast<float>(state.getProperty(kRangeProp, kDefaultRangeDb))));
        viewStyle.store(juce::jlimit(0, 1, static_cast<int>(state.getProperty(kViewProp, 0))));
        setUiScale(static_cast<float>(state.getProperty(kUiScaleProp, 1.0f)));
    }
}

// Entry point used by the plug-in wrappers.
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new TrimAudioProcessor();
}
