#include "PluginEditor.h"

PJESTuneAudioProcessorEditor::PJESTuneAudioProcessorEditor(
    PJESTuneAudioProcessor& processor)
    : AudioProcessorEditor(&processor),
      audioProcessor(processor)
{
    setSize(1000, 700);
    setResizable(true, true);
    setResizeLimits(800, 560, 1600, 1120);

    configureLabel(titleLabel, "PJES TUNE");
    configureLabel(subtitleLabel, "PROFESSIONAL VOCAL TUNING");

    configureLabel(pitchLabel, "INPUT PITCH");
    configureLabel(pitchValueLabel, "--");

    configureLabel(keyLabel, "KEY");
    configureLabel(scaleLabel, "SCALE");

    addAndMakeVisible(titleLabel);
    addAndMakeVisible(subtitleLabel);
    addAndMakeVisible(pitchLabel);
    addAndMakeVisible(pitchValueLabel);
    addAndMakeVisible(keyLabel);
    addAndMakeVisible(scaleLabel);

    configureKnob(speedSlider, "SPEED");
    configureKnob(strengthSlider, "STRENGTH");
    configureKnob(humanizeSlider, "HUMANIZE");
    configureKnob(sustainSlider, "SUSTAIN");
    configureKnob(shiftSlider, "SHIFT");
    configureKnob(mixSlider, "MIX");

    addAndMakeVisible(speedSlider);
    addAndMakeVisible(strengthSlider);
    addAndMakeVisible(humanizeSlider);
    addAndMakeVisible(sustainSlider);
    addAndMakeVisible(shiftSlider);
    addAndMakeVisible(mixSlider);

    keySelector.addItemList(
        {"C", "C#", "D", "D#", "E", "F",
         "F#", "G", "G#", "A", "A#", "B"}, 1);

    scaleSelector.addItemList(
        {"Chromatic", "Major", "Minor", "Harmonic Minor",
         "Melodic Minor", "Major Pentatonic", "Minor Pentatonic"}, 1);

    addAndMakeVisible(keySelector);
    addAndMakeVisible(scaleSelector);

    engineButton.setButtonText("ENGINE");
    formantButton.setButtonText("FORMANT");

    addAndMakeVisible(engineButton);
    addAndMakeVisible(formantButton);

    auto& state = audioProcessor.parameters;

    speedAttachment =
        std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(
            state, "SPEED", speedSlider);

    strengthAttachment =
        std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(
            state, "STRENGTH", strengthSlider);

    humanizeAttachment =
        std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(
            state, "HUMANIZE", humanizeSlider);

    sustainAttachment =
        std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(
            state, "SUSTAIN", sustainSlider);

    shiftAttachment =
        std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(
            state, "SHIFT", shiftSlider);

    mixAttachment =
        std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(
            state, "MIX", mixSlider);

    juce::Slider* knobControls[] = {
        &speedSlider, &strengthSlider, &humanizeSlider,
        &sustainSlider, &shiftSlider, &mixSlider
    };

    const juce::String knobNames[] = {
        "SPEED", "STRENGTH", "HUMANIZE",
        "SUSTAIN", "SHIFT", "MIX"
    };

    for (int i = 0; i < 6; ++i)
    {
        configureLabel(knobNameLabels[i], knobNames[i]);
        configureLabel(knobValueLabels[i], "");

        knobNameLabels[i].setFont(juce::Font(12.0f, juce::Font::bold));
        knobValueLabels[i].setFont(juce::Font(13.0f, juce::Font::bold));

        knobValueLabels[i].setColour(
            juce::Label::backgroundColourId,
            juce::Colour(0xffe8e0d1));

        knobValueLabels[i].setColour(
            juce::Label::textColourId,
            juce::Colour(0xff292b30));

        knobValueLabels[i].setOpaque(true);

        addAndMakeVisible(knobNameLabels[i]);
        addAndMakeVisible(knobValueLabels[i]);

        knobControls[i]->onValueChange = [this, i, control = knobControls[i]]()
        {
            const double value = control->getValue();

            const juce::String display = (i == 4)
                ? (value > 0.05
                    ? "+" + juce::String(value, 1) + " st"
                    : juce::String(value, 1) + " st")
                : juce::String(juce::roundToInt(value)) + "%";

            knobValueLabels[i].setText(
                display, juce::dontSendNotification);
        };

        knobControls[i]->onValueChange();
    }

    keyAttachment =
        std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(
            state, "KEY", keySelector);

    scaleAttachment =
        std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(
            state, "SCALE", scaleSelector);

    engineAttachment =
        std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(
            state, "ENGINE_ENABLED", engineButton);

    formantAttachment =
        std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(
            state, "FORMANT", formantButton);
}

void PJESTuneAudioProcessorEditor::configureKnob(
    juce::Slider& slider, const juce::String& label)
{
    slider.setLookAndFeel(&knobLookAndFeel);
    slider.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
    slider.setTextBoxStyle(juce::Slider::NoTextBox, false, 0, 0);
    slider.setName(label);
    slider.setColour(juce::Slider::rotarySliderFillColourId,
                     juce::Colour(0xffc39a57));
    slider.setColour(juce::Slider::rotarySliderOutlineColourId,
                     juce::Colour(0xff393d42));
    slider.setColour(juce::Slider::thumbColourId,
                     juce::Colour(0xfff0d7a5));
    slider.setColour(juce::Slider::textBoxTextColourId,
                     juce::Colour(0xff292b30));
    slider.setColour(juce::Slider::textBoxBackgroundColourId,
                     juce::Colour(0xffe8e0d1));
    slider.setColour(juce::Slider::textBoxOutlineColourId,
                     juce::Colours::transparentBlack);
}

void PJESTuneAudioProcessorEditor::configureLabel(
    juce::Label& label, const juce::String& text)
{
    label.setText(text, juce::dontSendNotification);
    label.setColour(juce::Label::textColourId,
                    juce::Colour(0xff30343a));
    label.setJustificationType(juce::Justification::centred);
}

void PJESTuneAudioProcessorEditor::paint(juce::Graphics& g)
{
    const auto background = juce::Colour(0xffe9e3d7);
    const auto darkPanel = juce::Colour(0xff18232d);
    const auto gold = juce::Colour(0xffc39a57);

    g.fillAll(background);

    auto bounds = getLocalBounds().toFloat();

    g.setColour(juce::Colour(0xffd5ccbd));
    g.drawRoundedRectangle(bounds.reduced(8.0f), 12.0f, 1.5f);

    auto header = bounds.removeFromTop(82.0f).reduced(18.0f, 8.0f);

    g.setColour(juce::Colour(0xfff4efe5));
    g.fillRoundedRectangle(header, 8.0f);

    g.setColour(gold);
    g.fillRoundedRectangle(header.removeFromLeft(5.0f), 2.0f);

    auto monitor = juce::Rectangle<float>(
        25.0f, 105.0f,
        getWidth() - 50.0f,
        190.0f);

    g.setColour(darkPanel);
    g.fillRoundedRectangle(monitor, 10.0f);

    g.setColour(juce::Colour(0xff344654));
    g.drawRoundedRectangle(monitor, 10.0f, 1.0f);

    g.setColour(gold);
    g.setFont(13.0f);
    g.drawText("REAL-TIME PITCH MONITOR",
               monitor.toNearestInt().reduced(18, 10)
                   .removeFromTop(22),
               juce::Justification::left);

    auto graph = monitor.reduced(20.0f, 45.0f);

    g.setColour(juce::Colour(0xff354552));

    for (int i = 0; i < 5; ++i)
    {
        const float y = graph.getY()
            + graph.getHeight() * static_cast<float>(i) / 4.0f;

        g.drawHorizontalLine(
            static_cast<int>(y),
            graph.getX(),
            graph.getRight());
    }

    for (int i = 0; i < 13; ++i)
    {
        const float x = graph.getX()
            + graph.getWidth() * static_cast<float>(i) / 12.0f;

        g.drawVerticalLine(
            static_cast<int>(x),
            graph.getY(),
            graph.getBottom());
    }

    g.setColour(gold);
    g.setFont(12.0f);
    g.drawText("PITCH TRACKING",
               graph.removeFromBottom(20.0f).toNearestInt(),
               juce::Justification::right);

    auto keyboard = juce::Rectangle<float>(
        25.0f, 315.0f,
        getWidth() - 50.0f,
        95.0f);

    g.setColour(juce::Colour(0xffd8d0c2));
    g.fillRoundedRectangle(keyboard, 7.0f);

    const int whiteKeys = 14;
    const float keyWidth = keyboard.getWidth()
        / static_cast<float>(whiteKeys);

    g.setColour(juce::Colour(0xfffaf8f2));

    for (int i = 0; i < whiteKeys; ++i)
    {
        auto key = juce::Rectangle<float>(
            keyboard.getX() + i * keyWidth,
            keyboard.getY(),
            keyWidth,
            keyboard.getHeight());

        g.fillRect(key.reduced(1.0f));
        g.setColour(juce::Colour(0xffb6afa3));
        g.drawRect(key, 0.7f);
        g.setColour(juce::Colour(0xfffaf8f2));
    }

    const int blackPattern[] = {1, 2, 4, 5, 6};

    g.setColour(juce::Colour(0xff15191e));

    for (int octave = 0; octave < 2; ++octave)
    {
        for (int note : blackPattern)
        {
            const float x = keyboard.getX()
                + (octave * 7 + note) * keyWidth
                - keyWidth * 0.30f;

            g.fillRoundedRectangle(
                x, keyboard.getY(),
                keyWidth * 0.60f,
                keyboard.getHeight() * 0.58f,
                2.0f);
        }
    }

    g.setColour(juce::Colour(0xffa98a56));
    g.setFont(12.0f);
    g.drawText("TUNING CONTROLS",
               25, 420, getWidth() - 50, 22,
               juce::Justification::centredLeft);
}

void PJESTuneAudioProcessorEditor::resized()
{
    auto area = getLocalBounds().reduced(25);

    auto header = area.removeFromTop(65);

    titleLabel.setBounds(header.removeFromLeft(250));
    subtitleLabel.setBounds(header.removeFromLeft(300));

    engineButton.setBounds(header.removeFromRight(110));

    pitchLabel.setBounds(35, 125, 140, 25);
    pitchValueLabel.setBounds(35, 155, 140, 65);

    keyLabel.setBounds(getWidth() - 260, 125, 90, 25);
    keySelector.setBounds(getWidth() - 260, 152, 90, 32);

    scaleLabel.setBounds(getWidth() - 155, 125, 120, 25);
    scaleSelector.setBounds(getWidth() - 155, 152, 120, 32);

    auto controls = juce::Rectangle<int>(
        25, 435, getWidth() - 50, 215);

    const int gap = 12;
    const int knobWidth = (controls.getWidth() - gap * 5) / 6;

    juce::Slider* knobs[] = {
        &speedSlider, &strengthSlider, &humanizeSlider,
        &sustainSlider, &shiftSlider, &mixSlider
    };

    for (int i = 0; i < 6; ++i)
    {
        const int x = controls.getX() + i * (knobWidth + gap);

        knobs[i]->setBounds(
            x, controls.getY(), knobWidth, 120);

        knobNameLabels[i].setBounds(
            x, controls.getY() + 120, knobWidth, 20);

        knobValueLabels[i].setBounds(
            x + (knobWidth - 76) / 2,
            controls.getY() + 143,
            76, 24);
    }

    formantButton.setBounds(
        getWidth() - 155, getHeight() - 45, 120, 28);
}
