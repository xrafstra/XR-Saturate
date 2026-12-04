#pragma once

#include <JuceHeader.h>
#include "PluginProcessor.h"

class XRLookAndFeel final : public juce::LookAndFeel_V4
{
public:
    XRLookAndFeel();

    void drawRotarySlider(
        juce::Graphics& graphics,
        int x,
        int y,
        int width,
        int height,
        float sliderPosition,
        float rotaryStartAngle,
        float rotaryEndAngle,
        juce::Slider& slider) override;

    static juce::Colour background();
    static juce::Colour panel();
    static juce::Colour accent();
    static juce::Colour text();
};

class XRSaturateAudioProcessorEditor final
    : public juce::AudioProcessorEditor,
      private juce::Timer
{
public:
    explicit XRSaturateAudioProcessorEditor(
        XRSaturateAudioProcessor& processorToUse);

    ~XRSaturateAudioProcessorEditor() override;

    void paint(juce::Graphics& graphics) override;
    void resized() override;

private:
    using SliderAttachment =
        juce::AudioProcessorValueTreeState::SliderAttachment;

    using ButtonAttachment =
        juce::AudioProcessorValueTreeState::ButtonAttachment;

    using ComboAttachment =
        juce::AudioProcessorValueTreeState::ComboBoxAttachment;

    static juce::String parameterId(
        const char* baseName,
        int index);

    void configureKnob(
        juce::Slider& slider,
        const juce::String& suffix);

    void timerCallback() override;
    void selectBand(int bandIndex);
    void connectSelectedBand();

    XRSaturateAudioProcessor& processor;
    XRLookAndFeel lookAndFeel;

    juce::Slider inputKnob;
    juce::Slider outputKnob;
    juce::Slider globalMixKnob;
    juce::Slider activeBandsSlider;

    juce::ToggleButton bypassButton { "BYPASS" };

    std::unique_ptr<SliderAttachment> inputAttachment;
    std::unique_ptr<SliderAttachment> outputAttachment;
    std::unique_ptr<SliderAttachment> globalMixAttachment;
    std::unique_ptr<SliderAttachment> activeBandsAttachment;
    std::unique_ptr<ButtonAttachment> bypassAttachment;

    std::array<
        juce::Slider,
        XRSaturateAudioProcessor::maximumCrossovers>
        crossoverSliders;

    std::array<
        std::unique_ptr<SliderAttachment>,
        XRSaturateAudioProcessor::maximumCrossovers>
        crossoverAttachments;

    std::array<
        juce::TextButton,
        XRSaturateAudioProcessor::maximumBands>
        bandButtons;

    juce::Slider driveKnob;
    juce::Slider bandMixKnob;
    juce::Slider levelKnob;

    juce::ComboBox styleBox;
    juce::ToggleButton enabledButton { "ENABLED" };

    std::unique_ptr<SliderAttachment> driveAttachment;
    std::unique_ptr<SliderAttachment> bandMixAttachment;
    std::unique_ptr<SliderAttachment> levelAttachment;
    std::unique_ptr<ComboAttachment> styleAttachment;
    std::unique_ptr<ButtonAttachment> enabledAttachment;

    int selectedBand = 0;
    int visibleBands = 3;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(
        XRSaturateAudioProcessorEditor)
};
