#include "PluginProcessor.h"
#include "PluginEditor.h"

namespace
{
constexpr double kSmoothingSeconds = 0.02; // 20 ms ramp on every gain change: no clicks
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
    const auto sign = invert->load() >= 0.5f ? -1.0f : 1.0f;
    return sign * juce::Decibels::decibelsToGain(db, -1000.0f);
}

void TrimAudioProcessor::prepareToPlay(double sampleRate, int)
{
    smoothedGain.reset(sampleRate, kSmoothingSeconds);
    smoothedGain.setCurrentAndTargetValue(computeTargetGain());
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

    smoothedGain.setTargetValue(computeTargetGain());

    if (smoothedGain.isSmoothing())
    {
        // Ramp: the same per-sample gain on every channel. A polarity switch ramps
        // through zero, so it does not click either.
        auto* const* channels = buffer.getArrayOfWritePointers();
        for (int i = 0; i < numSamples; ++i)
        {
            const auto g = smoothedGain.getNextValue();
            for (int ch = 0; ch < numChannels; ++ch)
                channels[ch][i] *= g;
        }
    }
    else
    {
        const auto g = smoothedGain.getTargetValue();
        if (!juce::exactlyEqual(g, 1.0f))
            for (int ch = 0; ch < numChannels; ++ch)
                buffer.applyGain(ch, 0, numSamples, g);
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
