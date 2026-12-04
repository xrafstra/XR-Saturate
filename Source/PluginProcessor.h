#pragma once

#include <JuceHeader.h>
#include <array>

class XRSaturateAudioProcessor final : public juce::AudioProcessor
{
public:
    static constexpr int maximumBands = 6;
    static constexpr int maximumCrossovers = maximumBands - 1;

    XRSaturateAudioProcessor();
    ~XRSaturateAudioProcessor() override = default;

    void prepareToPlay(
        double sampleRate,
        int maximumExpectedSamplesPerBlock) override;

    void releaseResources() override {}

    void reset() override;

    bool isBusesLayoutSupported(
        const BusesLayout& layouts) const override;

    void processBlock(
        juce::AudioBuffer<float>& buffer,
        juce::MidiBuffer& midiMessages) override;

    void processBlockBypassed(
        juce::AudioBuffer<float>& buffer,
        juce::MidiBuffer& midiMessages) override;

    juce::AudioProcessorEditor* createEditor() override;

    bool hasEditor() const override
    {
        return true;
    }

    const juce::String getName() const override
    {
        return JucePlugin_Name;
    }

    bool acceptsMidi() const override
    {
        return false;
    }

    bool producesMidi() const override
    {
        return false;
    }

    bool isMidiEffect() const override
    {
        return false;
    }

    double getTailLengthSeconds() const override
    {
        return 0.0;
    }

    int getNumPrograms() override
    {
        return 1;
    }

    int getCurrentProgram() override
    {
        return 0;
    }

    void setCurrentProgram(int) override {}

    const juce::String getProgramName(int) override
    {
        return {};
    }

    void changeProgramName(
        int,
        const juce::String&) override
    {
    }

    void getStateInformation(
        juce::MemoryBlock& destinationData) override;

    void setStateInformation(
        const void* data,
        int sizeInBytes) override;

    static juce::AudioProcessorValueTreeState::ParameterLayout
        createParameterLayout();

    juce::AudioProcessorValueTreeState parameters;

private:
    using LinkwitzRiley =
        juce::dsp::LinkwitzRileyFilter<float>;

    struct Crossover
    {
        LinkwitzRiley lowpass;
        LinkwitzRiley highpass;

        void prepare(
            const juce::dsp::ProcessSpec& specification)
        {
            lowpass.prepare(specification);
            highpass.prepare(specification);

            lowpass.setType(
                LinkwitzRiley::Type::lowpass);

            highpass.setType(
                LinkwitzRiley::Type::highpass);
        }

        void reset()
        {
            lowpass.reset();
            highpass.reset();
        }

        void setCutoff(float frequency)
        {
            lowpass.setCutoffFrequency(frequency);
            highpass.setCutoffFrequency(frequency);
        }
    };

    static juce::String parameterId(
        const char* baseName,
        int index);

    static float applySaturation(
        float input,
        int style) noexcept;

    void updateParameterTargets();

    void splitSignal(
        const juce::AudioBuffer<float>& input,
        int activeBandCount);

    std::array<Crossover, maximumCrossovers> crossovers;

    std::array<
        juce::AudioBuffer<float>,
        maximumBands> bandBuffers;

    juce::AudioBuffer<float> remainderBuffer;
    juce::AudioBuffer<float> dryBuffer;

    using Smoother = juce::SmoothedValue<
        float,
        juce::ValueSmoothingTypes::Linear>;

    Smoother inputGain;
    Smoother outputGain;
    Smoother globalMix;

    std::array<Smoother, maximumBands> drive;
    std::array<Smoother, maximumBands> bandMix;
    std::array<Smoother, maximumBands> bandLevel;

    std::atomic<float>* activeBandsParameter = nullptr;
    std::atomic<float>* inputParameter = nullptr;
    std::atomic<float>* outputParameter = nullptr;
    std::atomic<float>* globalMixParameter = nullptr;
    std::atomic<float>* bypassParameter = nullptr;

    std::array<
        std::atomic<float>*,
        maximumCrossovers> crossoverParameters {};

    std::array<
        std::atomic<float>*,
        maximumBands> enabledParameters {};

    std::array<
        std::atomic<float>*,
        maximumBands> styleParameters {};

    std::array<
        std::atomic<float>*,
        maximumBands> driveParameters {};

    std::array<
        std::atomic<float>*,
        maximumBands> bandMixParameters {};

    std::array<
        std::atomic<float>*,
        maximumBands> levelParameters {};

    int preparedBlockSize = 0;
    double currentSampleRate = 48000.0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(
        XRSaturateAudioProcessor)
};
