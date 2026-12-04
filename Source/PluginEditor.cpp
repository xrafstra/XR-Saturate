#include "PluginEditor.h"

//==============================================================================

juce::Colour XRLookAndFeel::background()
{
    return juce::Colour::fromString("FF2A2438");
}

juce::Colour XRLookAndFeel::panel()
{
    return juce::Colour::fromString("FF352F44");
}

juce::Colour XRLookAndFeel::accent()
{
    return juce::Colour::fromString("FF5C5470");
}

juce::Colour XRLookAndFeel::text()
{
    return juce::Colour::fromString("FFDBD8E3");
}

XRLookAndFeel::XRLookAndFeel()
{
    setColour(
        juce::Slider::textBoxTextColourId,
        text());

    setColour(
        juce::Slider::textBoxBackgroundColourId,
        panel());

    setColour(
        juce::Slider::textBoxOutlineColourId,
        juce::Colours::transparentBlack);

    setColour(
        juce::ComboBox::backgroundColourId,
        panel());

    setColour(
        juce::ComboBox::textColourId,
        text());

    setColour(
        juce::ComboBox::outlineColourId,
        accent());

    setColour(
        juce::PopupMenu::backgroundColourId,
        panel());

    setColour(
        juce::PopupMenu::textColourId,
        text());

    setColour(
        juce::TextButton::buttonColourId,
        panel());

    setColour(
        juce::TextButton::buttonOnColourId,
        accent());

    setColour(
        juce::TextButton::textColourOffId,
        text());

    setColour(
        juce::TextButton::textColourOnId,
        text());

    setColour(
        juce::ToggleButton::textColourId,
        text());
}

void XRLookAndFeel::drawRotarySlider(
    juce::Graphics& graphics,
    int x,
    int y,
    int width,
    int height,
    float sliderPosition,
    float rotaryStartAngle,
    float rotaryEndAngle,
    juce::Slider&)
{
    const float diameter =
        static_cast<float>(
            juce::jmin(width, height))
        - 16.0f;

    const juce::Rectangle<float> bounds(
        static_cast<float>(x)
            + (static_cast<float>(width)
               - diameter) * 0.5f,
        static_cast<float>(y) + 4.0f,
        diameter,
        diameter);

    const float angle =
        rotaryStartAngle
        + sliderPosition
        * (rotaryEndAngle - rotaryStartAngle);

    graphics.setColour(panel().brighter(0.12f));
    graphics.fillEllipse(bounds);

    const float radius =
        diameter * 0.5f - 5.0f;

    juce::Path backgroundArc;

    backgroundArc.addCentredArc(
        bounds.getCentreX(),
        bounds.getCentreY(),
        radius,
        radius,
        0.0f,
        rotaryStartAngle,
        rotaryEndAngle,
        true);

    graphics.setColour(accent().withAlpha(0.65f));

    graphics.strokePath(
        backgroundArc,
        juce::PathStrokeType(
            3.0f,
            juce::PathStrokeType::curved,
            juce::PathStrokeType::rounded));

    juce::Path valueArc;

    valueArc.addCentredArc(
        bounds.getCentreX(),
        bounds.getCentreY(),
        radius,
        radius,
        0.0f,
        rotaryStartAngle,
        angle,
        true);

    graphics.setColour(text());

    graphics.strokePath(
        valueArc,
        juce::PathStrokeType(
            3.0f,
            juce::PathStrokeType::curved,
            juce::PathStrokeType::rounded));

    juce::Path pointer;

    pointer.addRoundedRectangle(
        -1.5f,
        -radius + 8.0f,
        3.0f,
        radius * 0.42f,
        1.5f);

    graphics.fillPath(
        pointer,
        juce::AffineTransform::rotation(angle)
            .translated(
                bounds.getCentreX(),
                bounds.getCentreY()));
}

//==============================================================================

juce::String XRSaturateAudioProcessorEditor::parameterId(
    const char* baseName,
    int index)
{
    return juce::String(baseName)
        + juce::String(index + 1);
}

XRSaturateAudioProcessorEditor::XRSaturateAudioProcessorEditor(
    XRSaturateAudioProcessor& processorToUse)
    : AudioProcessorEditor(&processorToUse),
      processor(processorToUse)
{
    setLookAndFeel(&lookAndFeel);
    setOpaque(true);
    setResizable(false, false);
    setSize(900, 580);

    configureKnob(inputKnob, " dB");
    configureKnob(outputKnob, " dB");
    configureKnob(globalMixKnob, " %");

    activeBandsSlider.setSliderStyle(
        juce::Slider::LinearHorizontal);

    activeBandsSlider.setTextBoxStyle(
        juce::Slider::TextBoxRight,
        false,
        48,
        22);

    addAndMakeVisible(inputKnob);
    addAndMakeVisible(outputKnob);
    addAndMakeVisible(globalMixKnob);
    addAndMakeVisible(activeBandsSlider);
    addAndMakeVisible(bypassButton);

    inputAttachment =
        std::make_unique<SliderAttachment>(
            processor.parameters,
            "input",
            inputKnob);

    outputAttachment =
        std::make_unique<SliderAttachment>(
            processor.parameters,
            "output",
            outputKnob);

    globalMixAttachment =
        std::make_unique<SliderAttachment>(
            processor.parameters,
            "globalMix",
            globalMixKnob);

    activeBandsAttachment =
        std::make_unique<SliderAttachment>(
            processor.parameters,
            "activeBands",
            activeBandsSlider);

    bypassAttachment =
        std::make_unique<ButtonAttachment>(
            processor.parameters,
            "bypass",
            bypassButton);

    for (int index = 0;
         index < XRSaturateAudioProcessor::maximumCrossovers;
         ++index)
    {
        auto& slider =
            crossoverSliders[(size_t) index];

        slider.setSliderStyle(
            juce::Slider::LinearHorizontal);

        slider.setTextBoxStyle(
            juce::Slider::TextBoxRight,
            false,
            78,
            22);

        slider.setTextValueSuffix(" Hz");

        addAndMakeVisible(slider);

        crossoverAttachments[(size_t) index] =
            std::make_unique<SliderAttachment>(
                processor.parameters,
                parameterId("crossover", index),
                slider);
    }

    for (int index = 0;
         index < XRSaturateAudioProcessor::maximumBands;
         ++index)
    {
        auto& button =
            bandButtons[(size_t) index];

        button.setButtonText(
            "BAND " + juce::String(index + 1));

        button.setClickingTogglesState(false);

        button.onClick = [this, index]
        {
            selectBand(index);
        };

        addAndMakeVisible(button);
    }

    configureKnob(driveKnob, " %");
    configureKnob(bandMixKnob, " %");
    configureKnob(levelKnob, " dB");

    addAndMakeVisible(driveKnob);
    addAndMakeVisible(bandMixKnob);
    addAndMakeVisible(levelKnob);

    styleBox.addItem("Warm Tape", 1);
    styleBox.addItem("Clean Tube", 2);
    styleBox.addItem("Soft Clip", 3);
    styleBox.addItem("Hard Clip", 4);

    addAndMakeVisible(styleBox);
    addAndMakeVisible(enabledButton);

    visibleBands =
        juce::jlimit(
            1,
            XRSaturateAudioProcessor::maximumBands,
            juce::roundToInt(
                processor.parameters
                    .getRawParameterValue("activeBands")
                    ->load()));

    for (int index = 0;
         index < XRSaturateAudioProcessor::maximumBands;
         ++index)
    {
        bandButtons[(size_t) index].setVisible(
            index < visibleBands);
    }

    for (int index = 0;
         index < XRSaturateAudioProcessor::maximumCrossovers;
         ++index)
    {
        crossoverSliders[(size_t) index].setVisible(
            index < visibleBands - 1);
    }

    connectSelectedBand();
    startTimerHz(10);
}

XRSaturateAudioProcessorEditor::~XRSaturateAudioProcessorEditor()
{
    stopTimer();
    setLookAndFeel(nullptr);
}

void XRSaturateAudioProcessorEditor::configureKnob(
    juce::Slider& slider,
    const juce::String& suffix)
{
    slider.setSliderStyle(
        juce::Slider::RotaryHorizontalVerticalDrag);

    slider.setTextBoxStyle(
        juce::Slider::TextBoxBelow,
        false,
        76,
        22);

    slider.setTextValueSuffix(suffix);
}

void XRSaturateAudioProcessorEditor::selectBand(int bandIndex)
{
    selectedBand =
        juce::jlimit(
            0,
            juce::jmax(0, visibleBands - 1),
            bandIndex);

    connectSelectedBand();
    repaint();
}

void XRSaturateAudioProcessorEditor::connectSelectedBand()
{
    driveAttachment.reset();
    bandMixAttachment.reset();
    levelAttachment.reset();
    styleAttachment.reset();
    enabledAttachment.reset();

    driveAttachment =
        std::make_unique<SliderAttachment>(
            processor.parameters,
            parameterId("drive", selectedBand),
            driveKnob);

    bandMixAttachment =
        std::make_unique<SliderAttachment>(
            processor.parameters,
            parameterId("bandMix", selectedBand),
            bandMixKnob);

    levelAttachment =
        std::make_unique<SliderAttachment>(
            processor.parameters,
            parameterId("level", selectedBand),
            levelKnob);

    styleAttachment =
        std::make_unique<ComboAttachment>(
            processor.parameters,
            parameterId("style", selectedBand),
            styleBox);

    enabledAttachment =
        std::make_unique<ButtonAttachment>(
            processor.parameters,
            parameterId("enabled", selectedBand),
            enabledButton);

    for (int index = 0;
         index < XRSaturateAudioProcessor::maximumBands;
         ++index)
    {
        bandButtons[(size_t) index].setToggleState(
            index == selectedBand,
            juce::dontSendNotification);
    }
}

void XRSaturateAudioProcessorEditor::timerCallback()
{
    const int newBandCount =
        juce::jlimit(
            1,
            XRSaturateAudioProcessor::maximumBands,
            juce::roundToInt(
                processor.parameters
                    .getRawParameterValue("activeBands")
                    ->load()));

    if (newBandCount == visibleBands)
        return;

    visibleBands = newBandCount;

    if (selectedBand >= visibleBands)
    {
        selectedBand = visibleBands - 1;
        connectSelectedBand();
    }

    for (int index = 0;
         index < XRSaturateAudioProcessor::maximumBands;
         ++index)
    {
        bandButtons[(size_t) index].setVisible(
            index < visibleBands);
    }

    for (int index = 0;
         index < XRSaturateAudioProcessor::maximumCrossovers;
         ++index)
    {
        crossoverSliders[(size_t) index].setVisible(
            index < visibleBands - 1);
    }

    resized();
    repaint();
}

void XRSaturateAudioProcessorEditor::paint(
    juce::Graphics& graphics)
{
    graphics.fillAll(XRLookAndFeel::background());

    graphics.setColour(XRLookAndFeel::panel());

    graphics.fillRoundedRectangle(
        juce::Rectangle<float>(
            24.0f, 88.0f, 852.0f, 164.0f),
        12.0f);

    graphics.fillRoundedRectangle(
        juce::Rectangle<float>(
            24.0f, 270.0f, 852.0f, 286.0f),
        12.0f);

    graphics.setColour(XRLookAndFeel::text());

    graphics.setFont(
        juce::FontOptions(25.0f).withStyle("Bold"));

    graphics.drawText(
        "XR SATURATE",
        28, 18, 300, 34,
        juce::Justification::centredLeft);

    graphics.setColour(
        XRLookAndFeel::text().withAlpha(0.6f));

    graphics.setFont(juce::FontOptions(12.0f));

    graphics.drawText(
        "MULTIBAND SATURATION",
        30, 50, 250, 18,
        juce::Justification::centredLeft);

    graphics.drawText(
        "ZERO LATENCY",
        700, 27, 165, 20,
        juce::Justification::centredRight);

    graphics.setColour(XRLookAndFeel::text());

    graphics.setFont(
        juce::FontOptions(12.0f).withStyle("Bold"));

    graphics.drawText(
        "INPUT", inputKnob.getX(), 101,
        inputKnob.getWidth(), 18,
        juce::Justification::centred);

    graphics.drawText(
        "OUTPUT", outputKnob.getX(), 101,
        outputKnob.getWidth(), 18,
        juce::Justification::centred);

    graphics.drawText(
        "GLOBAL MIX", globalMixKnob.getX(), 101,
        globalMixKnob.getWidth(), 18,
        juce::Justification::centred);

    graphics.drawText(
        "DRIVE", driveKnob.getX(), 354,
        driveKnob.getWidth(), 18,
        juce::Justification::centred);

    graphics.drawText(
        "BAND MIX", bandMixKnob.getX(), 354,
        bandMixKnob.getWidth(), 18,
        juce::Justification::centred);

    graphics.drawText(
        "LEVEL", levelKnob.getX(), 354,
        levelKnob.getWidth(), 18,
        juce::Justification::centred);
}

void XRSaturateAudioProcessorEditor::resized()
{
    inputKnob.setBounds(42, 120, 104, 112);
    outputKnob.setBounds(154, 120, 104, 112);
    globalMixKnob.setBounds(266, 120, 104, 112);

    activeBandsSlider.setBounds(408, 116, 220, 28);
    bypassButton.setBounds(718, 116, 128, 32);

    for (int index = 0;
         index < XRSaturateAudioProcessor::maximumCrossovers;
         ++index)
    {
        crossoverSliders[(size_t) index].setBounds(
            408 + (index % 2) * 220,
            158 + (index / 2) * 28,
            210,
            24);
    }

    const int buttonWidth = 126;

    for (int index = 0;
         index < XRSaturateAudioProcessor::maximumBands;
         ++index)
    {
        bandButtons[(size_t) index].setBounds(
            42 + index * (buttonWidth + 10),
            288,
            buttonWidth,
            36);
    }

    driveKnob.setBounds(110, 372, 160, 154);
    bandMixKnob.setBounds(292, 372, 160, 154);
    levelKnob.setBounds(474, 372, 160, 154);

    styleBox.setBounds(650, 374, 190, 34);
    enabledButton.setBounds(676, 430, 132, 34);
}
