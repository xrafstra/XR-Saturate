#include "PluginProcessor.h"
#include "PluginEditor.h"

#include <cmath>
#include <memory>
#include <vector>

//==============================================================================
// Parameter IDs

juce::String XRSaturateAudioProcessor::parameterId(
    const char* baseName,
    int index)
{
    return juce::String(baseName)
        + juce::String(index + 1);
}

//==============================================================================
// Construction

XRSaturateAudioProcessor::XRSaturateAudioProcessor()
    : AudioProcessor(
        BusesProperties()
            .withInput(
                "Input",
                juce::AudioChannelSet::stereo(),
                true)
            .withOutput(
                "Output",
                juce::AudioChannelSet::stereo(),
                true)),
      parameters(
        *this,
        nullptr,
        "XRSaturateState",
        createParameterLayout())
{
    setLatencySamples(0);

    activeBandsParameter =
        parameters.getRawParameterValue("activeBands");

    inputParameter =
        parameters.getRawParameterValue("input");

    outputParameter =
        parameters.getRawParameterValue("output");

    globalMixParameter =
        parameters.getRawParameterValue("globalMix");

    bypassParameter =
        parameters.getRawParameterValue("bypass");

    for (int index = 0;
         index < maximumCrossovers;
         ++index)
    {
        crossoverParameters[(size_t) index] =
            parameters.getRawParameterValue(
                parameterId("crossover", index));
    }

    for (int index = 0;
         index < maximumBands;
         ++index)
    {
        enabledParameters[(size_t) index] =
            parameters.getRawParameterValue(
                parameterId("enabled", index));

        styleParameters[(size_t) index] =
            parameters.getRawParameterValue(
                parameterId("style", index));

        driveParameters[(size_t) index] =
            parameters.getRawParameterValue(
                parameterId("drive", index));

        bandMixParameters[(size_t) index] =
            parameters.getRawParameterValue(
                parameterId("bandMix", index));

        levelParameters[(size_t) index] =
            parameters.getRawParameterValue(
                parameterId("level", index));
    }
}

//==============================================================================
// Parameters

juce::AudioProcessorValueTreeState::ParameterLayout
XRSaturateAudioProcessor::createParameterLayout()
{
    using Parameter =
        std::unique_ptr<juce::RangedAudioParameter>;

    std::vector<Parameter> result;

    result.push_back(
        std::make_unique<juce::AudioParameterInt>(
            juce::ParameterID("activeBands", 1),
            "Active Bands",
            1,
            maximumBands,
            3));

    result.push_back(
        std::make_unique<juce::AudioParameterFloat>(
            juce::ParameterID("input", 1),
            "Input",
            juce::NormalisableRange<float>(
                -24.0f,
                24.0f,
                0.01f),
            0.0f,
            juce::AudioParameterFloatAttributes()
                .withLabel("dB")));

    result.push_back(
        std::make_unique<juce::AudioParameterFloat>(
            juce::ParameterID("output", 1),
            "Output",
            juce::NormalisableRange<float>(
                -24.0f,
                12.0f,
                0.01f),
            -1.0f,
            juce::AudioParameterFloatAttributes()
                .withLabel("dB")));

    result.push_back(
        std::make_unique<juce::AudioParameterFloat>(
            juce::ParameterID("globalMix", 1),
            "Global Mix",
            juce::NormalisableRange<float>(
                0.0f,
                100.0f,
                0.01f),
            100.0f,
            juce::AudioParameterFloatAttributes()
                .withLabel("%")));

    result.push_back(
        std::make_unique<juce::AudioParameterBool>(
            juce::ParameterID("bypass", 1),
            "Bypass",
            false));

    constexpr std::array<float, maximumCrossovers>
        crossoverDefaults
        {
            120.0f,
            400.0f,
            1200.0f,
            4000.0f,
            10000.0f
        };

    for (int index = 0;
         index < maximumCrossovers;
         ++index)
    {
        result.push_back(
            std::make_unique<juce::AudioParameterFloat>(
                juce::ParameterID(
                    parameterId("crossover", index),
                    1),
                "Crossover "
                    + juce::String(index + 1),
                juce::NormalisableRange<float>(
                    40.0f,
                    18000.0f,
                    0.01f,
                    0.3f),
                crossoverDefaults[(size_t) index],
                juce::AudioParameterFloatAttributes()
                    .withLabel("Hz")));
    }

    const juce::StringArray saturationStyles
    {
        "Warm Tape",
        "Clean Tube",
        "Soft Clip",
        "Hard Clip"
    };

    for (int index = 0;
         index < maximumBands;
         ++index)
    {
        const auto bandNumber =
            juce::String(index + 1);

        result.push_back(
            std::make_unique<juce::AudioParameterBool>(
                juce::ParameterID(
                    parameterId("enabled", index),
                    1),
                "Band " + bandNumber + " Enabled",
                true));

        result.push_back(
            std::make_unique<juce::AudioParameterChoice>(
                juce::ParameterID(
                    parameterId("style", index),
                    1),
                "Band " + bandNumber + " Style",
                saturationStyles,
                0));

        result.push_back(
            std::make_unique<juce::AudioParameterFloat>(
                juce::ParameterID(
                    parameterId("drive", index),
                    1),
                "Band " + bandNumber + " Drive",
                juce::NormalisableRange<float>(
                    0.0f,
                    100.0f,
                    0.01f),
                20.0f,
                juce::AudioParameterFloatAttributes()
                    .withLabel("%")));

        result.push_back(
            std::make_unique<juce::AudioParameterFloat>(
                juce::ParameterID(
                    parameterId("bandMix", index),
                    1),
                "Band " + bandNumber + " Mix",
                juce::NormalisableRange<float>(
                    0.0f,
                    100.0f,
                    0.01f),
                100.0f,
                juce::AudioParameterFloatAttributes()
                    .withLabel("%")));

        result.push_back(
            std::make_unique<juce::AudioParameterFloat>(
                juce::ParameterID(
                    parameterId("level", index),
                    1),
                "Band " + bandNumber + " Level",
                juce::NormalisableRange<float>(
                    -24.0f,
                    12.0f,
                    0.01f),
                0.0f,
                juce::AudioParameterFloatAttributes()
                    .withLabel("dB")));
    }

    return
    {
        result.begin(),
        result.end()
    };
}

//==============================================================================
// Preparation

void XRSaturateAudioProcessor::prepareToPlay(
    double sampleRate,
    int maximumExpectedSamplesPerBlock)
{
    currentSampleRate = sampleRate;

    preparedBlockSize =
        juce::jmax(
            1,
            maximumExpectedSamplesPerBlock);

    setLatencySamples(0);

    const int channelCount =
        juce::jmax(
            1,
            getTotalNumOutputChannels());

    const juce::dsp::ProcessSpec specification
    {
        sampleRate,
        static_cast<juce::uint32>(
            preparedBlockSize),
        static_cast<juce::uint32>(
            channelCount)
    };

    for (auto& crossover : crossovers)
        crossover.prepare(specification);

    for (auto& bandBuffer : bandBuffers)
    {
        bandBuffer.setSize(
            channelCount,
            preparedBlockSize,
            false,
            true,
            false);

        bandBuffer.clear();
    }

    remainderBuffer.setSize(
        channelCount,
        preparedBlockSize,
        false,
        true,
        false);

    remainderBuffer.clear();

    dryBuffer.setSize(
        channelCount,
        preparedBlockSize,
        false,
        true,
        false);

    dryBuffer.clear();

    constexpr double smoothingTimeSeconds = 0.02;

    inputGain.reset(
        sampleRate,
        smoothingTimeSeconds);

    outputGain.reset(
        sampleRate,
        smoothingTimeSeconds);

    globalMix.reset(
        sampleRate,
        smoothingTimeSeconds);

    inputGain.setCurrentAndTargetValue(
        juce::Decibels::decibelsToGain(
            inputParameter->load()));

    outputGain.setCurrentAndTargetValue(
        juce::Decibels::decibelsToGain(
            outputParameter->load()));

    globalMix.setCurrentAndTargetValue(
        globalMixParameter->load() * 0.01f);

    for (int index = 0;
         index < maximumBands;
         ++index)
    {
        drive[(size_t) index].reset(
            sampleRate,
            smoothingTimeSeconds);

        bandMix[(size_t) index].reset(
            sampleRate,
            smoothingTimeSeconds);

        bandLevel[(size_t) index].reset(
            sampleRate,
            smoothingTimeSeconds);

        drive[(size_t) index]
            .setCurrentAndTargetValue(
                driveParameters[(size_t) index]
                    ->load());

        bandMix[(size_t) index]
            .setCurrentAndTargetValue(
                bandMixParameters[(size_t) index]
                    ->load() * 0.01f);

        bandLevel[(size_t) index]
            .setCurrentAndTargetValue(
                juce::Decibels::decibelsToGain(
                    levelParameters[(size_t) index]
                        ->load()));
    }

    updateParameterTargets();
    reset();
}

void XRSaturateAudioProcessor::reset()
{
    for (auto& crossover : crossovers)
        crossover.reset();

    for (auto& bandBuffer : bandBuffers)
        bandBuffer.clear();

    remainderBuffer.clear();
    dryBuffer.clear();
}

//==============================================================================
// Bus support

bool XRSaturateAudioProcessor::isBusesLayoutSupported(
    const BusesLayout& layouts) const
{
    const auto inputLayout =
        layouts.getMainInputChannelSet();

    const auto outputLayout =
        layouts.getMainOutputChannelSet();

    if (inputLayout != outputLayout)
        return false;

    return outputLayout
            == juce::AudioChannelSet::mono()
        || outputLayout
            == juce::AudioChannelSet::stereo();
}

//==============================================================================
// Parameter smoothing and crossover updates

void XRSaturateAudioProcessor::updateParameterTargets()
{
    inputGain.setTargetValue(
        juce::Decibels::decibelsToGain(
            inputParameter->load()));

    outputGain.setTargetValue(
        juce::Decibels::decibelsToGain(
            outputParameter->load()));

    globalMix.setTargetValue(
        globalMixParameter->load() * 0.01f);

    const auto maximumCutoff =
        static_cast<float>(
            currentSampleRate * 0.475);

    for (int index = 0;
         index < maximumCrossovers;
         ++index)
    {
        const float requestedCutoff =
            crossoverParameters[(size_t) index]
                ->load();

        const float safeCutoff =
            juce::jlimit(
                20.0f,
                maximumCutoff,
                requestedCutoff);

        crossovers[(size_t) index]
            .setCutoff(safeCutoff);
    }

    for (int index = 0;
         index < maximumBands;
         ++index)
    {
        drive[(size_t) index].setTargetValue(
            driveParameters[(size_t) index]
                ->load());

        bandMix[(size_t) index].setTargetValue(
            bandMixParameters[(size_t) index]
                ->load() * 0.01f);

        bandLevel[(size_t) index].setTargetValue(
            juce::Decibels::decibelsToGain(
                levelParameters[(size_t) index]
                    ->load()));
    }
}

//==============================================================================
// Saturation models

float XRSaturateAudioProcessor::applySaturation(
    float input,
    int style) noexcept
{
    switch (style)
    {
        case 0:
        {
            // Warm Tape:
            // Odd-dominant polynomial derived from the target
            // harmonic ladder. Deliberately not oversampled.
            const float limitedInput =
                juce::jlimit(
                    -2.0f,
                    2.0f,
                    input);

            const float squared =
                limitedInput * limitedInput;

            const float cubed =
                limitedInput * squared;

            const float fifth =
                cubed * squared;

            const float seventh =
                fifth * squared;

            return limitedInput
                - 0.5820f * cubed
                + 0.1827f * fifth
                - 0.0103f * seventh;
        }

        case 1:
        {
            // Clean Tube:
            // Mild asymmetric saturation.
            if (input >= 0.0f)
            {
                return std::tanh(input * 1.15f)
                    / std::tanh(1.15f);
            }

            return std::tanh(input * 0.92f)
                / std::tanh(0.92f);
        }

        case 2:
        {
            // Soft Clip.
            return std::tanh(input * 1.7f)
                / std::tanh(1.7f);
        }

        case 3:
        {
            // Hard Clip.
            return juce::jlimit(
                -1.0f,
                1.0f,
                input);
        }

        default:
            return input;
    }
}

//==============================================================================
// Multiband splitting

void XRSaturateAudioProcessor::splitSignal(
    const juce::AudioBuffer<float>& input,
    int activeBandCount)
{
    const int channelCount =
        input.getNumChannels();

    const int sampleCount =
        input.getNumSamples();

    remainderBuffer.clear();

    for (int channel = 0;
         channel < channelCount;
         ++channel)
    {
        remainderBuffer.copyFrom(
            channel,
            0,
            input,
            channel,
            0,
            sampleCount);
    }

    for (auto& bandBuffer : bandBuffers)
        bandBuffer.clear();

    if (activeBandCount <= 1)
    {
        for (int channel = 0;
             channel < channelCount;
             ++channel)
        {
            bandBuffers[0].copyFrom(
                channel,
                0,
                remainderBuffer,
                channel,
                0,
                sampleCount);
        }

        return;
    }

    for (int splitIndex = 0;
         splitIndex < activeBandCount - 1;
         ++splitIndex)
    {
        auto& lowBand =
            bandBuffers[(size_t) splitIndex];

        for (int channel = 0;
             channel < channelCount;
             ++channel)
        {
            lowBand.copyFrom(
                channel,
                0,
                remainderBuffer,
                channel,
                0,
                sampleCount);
        }

        juce::dsp::AudioBlock<float>
            lowFullBlock(lowBand);

        juce::dsp::AudioBlock<float>
            highFullBlock(remainderBuffer);

        auto lowBlock =
            lowFullBlock.getSubBlock(
                0,
                static_cast<size_t>(sampleCount));

        auto highBlock =
            highFullBlock.getSubBlock(
                0,
                static_cast<size_t>(sampleCount));

        juce::dsp::ProcessContextReplacing<float>
            lowContext(lowBlock);

        juce::dsp::ProcessContextReplacing<float>
            highContext(highBlock);

        crossovers[(size_t) splitIndex]
            .lowpass.process(lowContext);

        crossovers[(size_t) splitIndex]
            .highpass.process(highContext);
    }

    auto& highestBand =
        bandBuffers[
            (size_t) (activeBandCount - 1)];

    for (int channel = 0;
         channel < channelCount;
         ++channel)
    {
        highestBand.copyFrom(
            channel,
            0,
            remainderBuffer,
            channel,
            0,
            sampleCount);
    }
}

//==============================================================================
// Main audio processing

void XRSaturateAudioProcessor::processBlock(
    juce::AudioBuffer<float>& buffer,
    juce::MidiBuffer& midiMessages)
{
    juce::ignoreUnused(midiMessages);
    juce::ScopedNoDenormals noDenormals;

    const int inputChannelCount =
        getTotalNumInputChannels();

    const int outputChannelCount =
        getTotalNumOutputChannels();

    const int sampleCount =
        buffer.getNumSamples();

    for (int channel = inputChannelCount;
         channel < outputChannelCount;
         ++channel)
    {
        buffer.clear(
            channel,
            0,
            sampleCount);
    }

    if (sampleCount == 0)
        return;

    if (sampleCount > preparedBlockSize)
    {
        // A correctly behaving host calls prepareToPlay with
        // a sufficient maximum block size. Leave the input
        // untouched if a host breaks that contract.
        jassertfalse;
        return;
    }

    // Exact internal bypass: input is left unchanged.
    if (bypassParameter->load() >= 0.5f)
        return;

    updateParameterTargets();

    const int channelCount =
        juce::jmin(
            buffer.getNumChannels(),
            dryBuffer.getNumChannels());

    dryBuffer.clear();

    for (int channel = 0;
         channel < channelCount;
         ++channel)
    {
        dryBuffer.copyFrom(
            channel,
            0,
            buffer,
            channel,
            0,
            sampleCount);
    }

    // Smoothed input gain.
    for (int sample = 0;
         sample < sampleCount;
         ++sample)
    {
        const float gain =
            inputGain.getNextValue();

        for (int channel = 0;
             channel < channelCount;
             ++channel)
        {
            buffer.setSample(
                channel,
                sample,
                buffer.getSample(channel, sample)
                    * gain);
        }
    }

    const int activeBandCount =
        juce::jlimit(
            1,
            maximumBands,
            juce::roundToInt(
                activeBandsParameter->load()));

    splitSignal(
        buffer,
        activeBandCount);

    buffer.clear();

    constexpr float internalCompensationDb =
        2.0f;

    const float internalCompensation =
        juce::Decibels::decibelsToGain(
            internalCompensationDb);

    for (int bandIndex = 0;
         bandIndex < activeBandCount;
         ++bandIndex)
    {
        const bool bandEnabled =
            enabledParameters[(size_t) bandIndex]
                ->load() >= 0.5f;

        const int style =
            juce::jlimit(
                0,
                3,
                juce::roundToInt(
                    styleParameters[(size_t) bandIndex]
                        ->load()));

        auto& currentBand =
            bandBuffers[(size_t) bandIndex];

        for (int sample = 0;
             sample < sampleCount;
             ++sample)
        {
            const float driveAmount =
                drive[(size_t) bandIndex]
                    .getNextValue();

            const float mixAmount =
                bandMix[(size_t) bandIndex]
                    .getNextValue();

            const float levelGain =
                bandLevel[(size_t) bandIndex]
                    .getNextValue();

            const float driveDb =
                (driveAmount - 20.0f) * 0.18f;

            const float driveGain =
                juce::Decibels::decibelsToGain(
                    driveDb);

            for (int channel = 0;
                 channel < channelCount;
                 ++channel)
            {
                const float dryBandSample =
                    currentBand.getSample(
                        channel,
                        sample);

                float wetBandSample =
                    dryBandSample;

                if (bandEnabled)
                {
                    wetBandSample =
                        applySaturation(
                            dryBandSample * driveGain,
                            style);

                    wetBandSample *=
                        internalCompensation;
                }

                const float mixedBandSample =
                    dryBandSample
                    + mixAmount
                    * (wetBandSample
                       - dryBandSample);

                buffer.addSample(
                    channel,
                    sample,
                    mixedBandSample * levelGain);
            }
        }
    }

    // Smoothed output gain and global wet/dry mix.
    for (int sample = 0;
         sample < sampleCount;
         ++sample)
    {
        const float currentOutputGain =
            outputGain.getNextValue();

        const float currentGlobalMix =
            globalMix.getNextValue();

        for (int channel = 0;
             channel < channelCount;
             ++channel)
        {
            const float originalDrySample =
                dryBuffer.getSample(
                    channel,
                    sample);

            const float processedSample =
                buffer.getSample(
                    channel,
                    sample)
                * currentOutputGain;

            const float result =
                originalDrySample
                + currentGlobalMix
                * (processedSample
                   - originalDrySample);

            buffer.setSample(
                channel,
                sample,
                result);
        }
    }
}

void XRSaturateAudioProcessor::processBlockBypassed(
    juce::AudioBuffer<float>& buffer,
    juce::MidiBuffer& midiMessages)
{
    juce::ignoreUnused(
        buffer,
        midiMessages);

    // Deliberately empty. The host receives its input
    // unchanged and the plugin reports zero latency.
}

//==============================================================================
// State saving and loading

void XRSaturateAudioProcessor::getStateInformation(
    juce::MemoryBlock& destinationData)
{
    const auto state =
        parameters.copyState();

    const auto xml =
        state.createXml();

    if (xml != nullptr)
    {
        copyXmlToBinary(
            *xml,
            destinationData);
    }
}

void XRSaturateAudioProcessor::setStateInformation(
    const void* data,
    int sizeInBytes)
{
    const auto xml =
        getXmlFromBinary(
            data,
            sizeInBytes);

    if (xml == nullptr)
        return;

    if (!xml->hasTagName(
            parameters.state.getType()))
    {
        return;
    }

    parameters.replaceState(
        juce::ValueTree::fromXml(*xml));

    if (currentSampleRate > 0.0)
        updateParameterTargets();
}

//==============================================================================
// Editor and plugin factory

juce::AudioProcessorEditor*
XRSaturateAudioProcessor::createEditor()
{
    return new XRSaturateAudioProcessorEditor(
        *this);
}

juce::AudioProcessor*
JUCE_CALLTYPE createPluginFilter()
{
    return new XRSaturateAudioProcessor();
}
