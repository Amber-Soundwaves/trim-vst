#include "PluginProcessor.h"
#include "PluginEditor.h"

namespace
{
constexpr double kSmoothingSeconds = 0.02;        // 20 ms ramp on every gain change: no clicks
constexpr double kZeroCrossTimeoutSeconds = 0.05; // max wait for a zero crossing (covers a 20 Hz half period)
constexpr double kFallbackRampSeconds = 0.005;    // ramp through zero if no crossing arrives
constexpr double kSilenceThreshold = 1.0e-5;      // -100 dBFS: treated as a zero crossing
const juce::Identifier kRangeProp{"rangeDb"};
const juce::Identifier kViewProp{"viewStyle"};
const juce::Identifier kSkinProp{"skin"};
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

    auto gainToText = [](float value, int)
    { return juce::String::formatted("%+.3f dB", std::abs(value) < 0.0005f ? 0.0 : static_cast<double>(value)); };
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

double TrimAudioProcessor::computeTargetGain() const
{
    const auto range = static_cast<double>(rangeDb.load());
    // The host parameter is a float: snap it to the exact 0.001 dB grid in double,
    // so that e.g. "0.000" is exactly 0 dB (bit-transparent) and not ~2e-6 dB.
    const auto snapped = std::round(static_cast<double>(gainDb->load()) * 1000.0) / 1000.0;
    const auto db = juce::jlimit(-range, range, snapped);
    return juce::Decibels::decibelsToGain(db, -1000.0);
}

void TrimAudioProcessor::prepareToPlay(double sampleRate, int)
{
    smoothedGain.reset(sampleRate, kSmoothingSeconds);
    smoothedGain.setCurrentAndTargetValue(computeTargetGain());

    zeroCrossTimeoutSamples = juce::jmax(1, juce::roundToInt(sampleRate * kZeroCrossTimeoutSeconds));
    fallbackRampSamples = juce::jmax(1, juce::roundToInt(sampleRate * kFallbackRampSeconds));

    for (auto& st : polarity)
        st = PolarityState{targetSign(), 0.0, 0, -1};
}

double TrimAudioProcessor::nextPolarityFactor(PolarityState& st, double x, double target) const
{
    double factor = st.sign;

    if (st.rampPos >= 0)
    {
        // Fallback: linear ramp from sign to -sign.
        const auto t = static_cast<double>(st.rampPos) / static_cast<double>(fallbackRampSamples);
        factor = st.sign * (1.0 - 2.0 * t);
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
        const auto crossing = (st.prevInput < 0.0) != (x < 0.0) || std::abs(x) < kSilenceThreshold;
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
    processSamples(buffer);
}

void TrimAudioProcessor::processBlock(juce::AudioBuffer<double>& buffer, juce::MidiBuffer&)
{
    processSamples(buffer);
}

template <typename SampleType> void TrimAudioProcessor::processSamples(juce::AudioBuffer<SampleType>& buffer)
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
                const auto x = static_cast<double>(channels[ch][i]);
                channels[ch][i] = static_cast<SampleType>(x * g * nextPolarityFactor(polarity[(size_t)ch], x, target));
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
                st.prevInput = static_cast<double>(buffer.getSample(ch, numSamples - 1));

            const auto factor = g * st.sign;
            if (!juce::exactlyEqual(factor, 1.0))
                buffer.applyGain(ch, 0, numSamples, static_cast<SampleType>(factor));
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
    state.setProperty(kSkinProp, skin.load(), nullptr);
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
        skin.store(juce::jlimit(0, 1, static_cast<int>(state.getProperty(kSkinProp, 0))));
        setUiScale(static_cast<float>(state.getProperty(kUiScaleProp, 1.0f)));
    }
}

// Entry point used by the plug-in wrappers.
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new TrimAudioProcessor();
}
