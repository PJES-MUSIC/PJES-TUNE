#include "PluginEditor.h"

#include <cmath>

namespace
{
    constexpr int designWidth = 960;
    constexpr int designHeight = 760;

    const juce::Colour cream       (0xffead5b7);
    const juce::Colour lightCream  (0xfffcf2e6);
    const juce::Colour panelCream  (0xfff3e4cf);
    const juce::Colour gold        (0xffd5ac6a);
    const juce::Colour darkGold    (0xff947044);
    const juce::Colour bronze      (0xff75552f);
    const juce::Colour navy        (0xff061c2a);
    const juce::Colour display     (0xff0a1d2b);
    const juce::Colour cyan        (0xff22ddf0);
    const juce::Colour charcoal    (0xff17191b);

    void drawMetalBorder(juce::Graphics& g,
                         juce::Rectangle<float> bounds,
                         float radius)
    {
        juce::ColourGradient gradient(
            juce::Colour(0xfffff1d9), bounds.getX(), bounds.getY(),
            juce::Colour(0xff987044), bounds.getX(), bounds.getBottom(),
            false);

        gradient.addColour(0.35, gold);
        gradient.addColour(0.65, juce::Colour(0xfff8e5c6));

        g.setGradientFill(gradient);
        g.fillRoundedRectangle(bounds, radius);

        g.setColour(juce::Colour(0xff896a42));
        g.drawRoundedRectangle(bounds, radius, 1.0f);
    }
}

PJESTuneAudioProcessorEditor::PJESTuneAudioProcessorEditor(
    PJESTuneAudioProcessor& processor)
    : AudioProcessorEditor(&processor),
      audioProcessor(processor)
{
    setSize(960, 760);
    setResizable(true, true);
    setResizeLimits(800, 560, 1600, 1267);

    configureLabel(titleLabel, "PJES TUNE");
    titleLabel.setFont(juce::Font("Georgia", 47.0f, juce::Font::bold));
    titleLabel.setColour(juce::Label::textColourId,
                         juce::Colour(0xff101e29));

    configureLabel(subtitleLabel, "PROFESSIONAL VOCAL TUNING");
    subtitleLabel.setFont(juce::Font(19.0f, juce::Font::bold));
    subtitleLabel.setColour(juce::Label::textColourId,
                            juce::Colour(0xff17232e));

    configureLabel(pitchLabel, "INPUT PITCH");
    pitchLabel.setFont(juce::Font(19.0f, juce::Font::bold));
    pitchLabel.setColour(juce::Label::textColourId,
                         juce::Colour(0xfff5f3f0));

    configureLabel(pitchValueLabel, "--");
    pitchValueLabel.setFont(juce::Font(51.0f, juce::Font::bold));
    pitchValueLabel.setColour(juce::Label::textColourId, cyan);

    configureLabel(frequencyValueLabel, "-- Hz");
    frequencyValueLabel.setFont(juce::Font(19.0f, juce::Font::bold));
    frequencyValueLabel.setColour(juce::Label::textColourId, lightCream);

    configureLabel(keyLabel, "KEY");
    configureLabel(scaleLabel, "SCALE");

    keyLabel.setFont(juce::Font(16.0f, juce::Font::bold));
    scaleLabel.setFont(juce::Font(16.0f, juce::Font::bold));

    for (auto* label : {
        &titleLabel, &subtitleLabel, &pitchLabel,
        &pitchValueLabel, &frequencyValueLabel, &keyLabel, &scaleLabel
    })
        addAndMakeVisible(*label);

    configureKnob(speedSlider, "SPEED");
    configureKnob(strengthSlider, "STRENGTH");
    configureKnob(humanizeSlider, "HUMANIZE");
    configureKnob(sustainSlider, "SUSTAIN");
    configureKnob(shiftSlider, "SHIFT");
    configureKnob(mixSlider, "MIX");

    for (auto* slider : {
        &speedSlider, &strengthSlider, &humanizeSlider,
        &sustainSlider, &shiftSlider, &mixSlider
    })
        addAndMakeVisible(*slider);

    keySelector.addItemList(
        {"C", "C#", "D", "D#", "E", "F",
         "F#", "G", "G#", "A", "A#", "B"}, 1);

    scaleSelector.addItemList(
        {"Chromatic", "Major", "Minor", "Harmonic Minor",
         "Melodic Minor", "Major Pentatonic", "Minor Pentatonic"}, 1);

    for (auto* selector : {&keySelector, &scaleSelector})
    {
        selector->setColour(juce::ComboBox::backgroundColourId,
                            lightCream);
        selector->setColour(juce::ComboBox::textColourId,
                            charcoal);
        selector->setColour(juce::ComboBox::outlineColourId,
                            darkGold);
        selector->setColour(juce::ComboBox::arrowColourId,
                            charcoal);
        selector->setJustificationType(juce::Justification::centredLeft);
        addAndMakeVisible(*selector);
    }

    engineButton.setButtonText("⚙  ENGINE");
    formantButton.setButtonText("FORMANT");

    engineButton.setColour(
        juce::ToggleButton::textColourId, charcoal);
    formantButton.setColour(
        juce::ToggleButton::textColourId, lightCream);

    engineButton.setColour(
        juce::ToggleButton::tickColourId, darkGold);
    formantButton.setColour(
        juce::ToggleButton::tickColourId, cyan);

    engineButton.setLookAndFeel(&knobLookAndFeel);
    formantButton.setLookAndFeel(&knobLookAndFeel);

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
        knobNameLabels[i].setFont(
            juce::Font(15.0f, juce::Font::bold));

        configureLabel(knobValueLabels[i], "");
        knobValueLabels[i].setFont(
            juce::Font(17.0f, juce::Font::bold));

        knobValueLabels[i].setColour(
            juce::Label::backgroundColourId,
            juce::Colours::transparentBlack);
        knobValueLabels[i].setColour(
            juce::Label::textColourId,
            juce::Colour(0xffffe7ad));
        knobValueLabels[i].setColour(
            juce::Label::outlineColourId,
            juce::Colours::transparentBlack);
        knobValueLabels[i].setBorderSize(
            juce::BorderSize<int>(0));
        knobValueLabels[i].setOpaque(false);

        addAndMakeVisible(knobNameLabels[i]);
        addAndMakeVisible(knobValueLabels[i]);

        knobControls[i]->onValueChange =
            [this, i, control = knobControls[i]]()
        {
            const double value = control->getValue();

            const juce::String displayText = (i == 4)
                ? juce::String(value > 0.0 ? "+" : "")
                    + juce::String(value, 1) + " st"
                : juce::String(juce::roundToInt(value)) + "%";

            knobValueLabels[i].setText(
                displayText, juce::dontSendNotification);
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

    startTimerHz(30);
}

void PJESTuneAudioProcessorEditor::configureKnob(
    juce::Slider& slider, const juce::String& label)
{
    slider.setLookAndFeel(&knobLookAndFeel);
    slider.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
    slider.setTextBoxStyle(juce::Slider::NoTextBox, false, 0, 0);
    slider.setName(label);

    slider.setColour(juce::Slider::rotarySliderFillColourId, gold);
    slider.setColour(juce::Slider::rotarySliderOutlineColourId, charcoal);
    slider.setColour(juce::Slider::thumbColourId, lightCream);
}

void PJESTuneAudioProcessorEditor::configureLabel(
    juce::Label& label, const juce::String& text)
{
    label.setText(text, juce::dontSendNotification);
    label.setColour(juce::Label::textColourId, charcoal);
    label.setJustificationType(juce::Justification::centred);
}

void PJESTuneAudioProcessorEditor::paint(juce::Graphics& g)
{
    const float sx = static_cast<float>(getWidth()) / designWidth;
    const float sy = static_cast<float>(getHeight()) / designHeight;

    g.fillAll(charcoal);

    g.addTransform(juce::AffineTransform::scale(sx, sy));

    // Main champagne chassis
    juce::ColourGradient chassisGradient(
        juce::Colour(0xfffff5e7), 0.0f, 40.0f,
        juce::Colour(0xffd9bd96), 0.0f, 755.0f, false);

    chassisGradient.addColour(0.48, cream);
    chassisGradient.addColour(0.78, panelCream);

    g.setGradientFill(chassisGradient);
    g.fillRoundedRectangle(
        5.0f, 40.0f, 950.0f, 713.0f, 16.0f);

    drawMetalBorder(g, {7.0f, 41.0f, 946.0f, 711.0f}, 15.0f);

    // Dark macOS-style title bar
    juce::ColourGradient titleGradient(
        juce::Colour(0xff383a3c), 0.0f, 0.0f,
        juce::Colour(0xff111315), 0.0f, 39.0f, false);

    g.setGradientFill(titleGradient);
    g.fillRoundedRectangle(0.0f, 0.0f, 960.0f, 39.0f, 11.0f);

    const juce::Colour trafficLights[] = {
        juce::Colour(0xffff5f57),
        juce::Colour(0xffffbd2e),
        juce::Colour(0xff28c840)
    };

    for (int i = 0; i < 3; ++i)
    {
        g.setColour(trafficLights[i]);
        g.fillEllipse(13.0f + i * 23.0f, 11.0f, 15.0f, 15.0f);
    }

    g.setColour(juce::Colours::white);
    g.setFont(juce::Font(18.0f, juce::Font::bold));
    g.drawText("PJES TUNE", 350, 5, 260, 28,
               juce::Justification::centred);

    // Header panel
    drawMetalBorder(g, {16.0f, 47.0f, 928.0f, 101.0f}, 12.0f);

    g.setColour(lightCream);
    g.fillRoundedRectangle(20.0f, 51.0f, 920.0f, 92.0f, 9.0f);

    // Text-only brand identification; original logo asset is not available.
    g.setColour(juce::Colour(0xff174d78));
    g.setFont(juce::Font(23.0f, juce::Font::bold | juce::Font::italic));
    g.drawText("PJES", 35, 73, 165, 34,
               juce::Justification::centred);

    g.setFont(juce::Font(12.0f, juce::Font::bold));
    g.drawText("TECHNOLOGIES", 35, 106, 165, 20,
               juce::Justification::centred);

    g.setColour(gold);
    g.fillRect(213.0f, 58.0f, 3.0f, 80.0f);

    // Recessed pitch monitor
    drawMetalBorder(g, {22.0f, 155.0f, 916.0f, 240.0f}, 23.0f);

    g.setColour(navy);
    g.fillRoundedRectangle(28.0f, 161.0f, 904.0f, 228.0f, 19.0f);

    g.setColour(juce::Colour(0xffffd078));
    g.setFont(juce::Font(22.0f, juce::Font::bold));
    g.drawText("REAL-TIME PITCH MONITOR",
               40, 166, 500, 31,
               juce::Justification::centredLeft);

    // Input pitch panel
    g.setColour(display);
    g.fillRoundedRectangle(42.0f, 205.0f, 184.0f, 162.0f, 12.0f);

    g.setColour(juce::Colour(0xff345467));
    g.drawRoundedRectangle(42.0f, 205.0f, 184.0f, 162.0f, 12.0f, 1.0f);



    // Pitch graph
    juce::Rectangle<float> graph(287.0f, 204.0f, 624.0f, 145.0f);

    g.setColour(display);
    g.fillRoundedRectangle(graph, 5.0f);

    g.setColour(juce::Colour(0xff31536a));

    for (int i = 0; i < 5; ++i)
    {
        const float y = graph.getY()
            + graph.getHeight() * static_cast<float>(i) / 4.0f;

        g.drawHorizontalLine(
            static_cast<int>(y), graph.getX(), graph.getRight());
    }

    for (int i = 0; i < 11; ++i)
    {
        const float x = graph.getX()
            + graph.getWidth() * static_cast<float>(i) / 10.0f;

        g.drawVerticalLine(
            static_cast<int>(x), graph.getY(), graph.getBottom());
    }

    g.setColour(lightCream);
    g.setFont(juce::Font(16.0f, juce::Font::bold));

    const char* noteNames[] = {"C5", "C4", "C3", "C2"};

    for (int i = 0; i < 4; ++i)
    {
        const int y = 211 + i * 43;
        g.drawText(noteNames[i], 238, y, 43, 24,
                   juce::Justification::centred);
    }

    // Live vocal pitch history.
    juce::Path livePitchTrace;
    juce::Path pitchMarkers;
    juce::Path pitchMarkerGlows;
    bool traceStarted = false;

    constexpr float lowestMidiNote = 36.0f;  // C2
    constexpr float highestMidiNote = 72.0f; // C5

    for (int i = 0; i < pitchHistorySize; ++i)
    {
        const int historyIndex =
            (pitchHistoryPosition + i) % pitchHistorySize;

        if (!pitchHistoryValid[static_cast<size_t>(historyIndex)])
        {
            traceStarted = false;
            continue;
        }

        const float midiNote =
            pitchHistory[static_cast<size_t>(historyIndex)];

        const float normalizedPitch = juce::jlimit(
            0.0f, 1.0f,
            (midiNote - lowestMidiNote)
            / (highestMidiNote - lowestMidiNote));

        const float x = graph.getX()
            + graph.getWidth() * static_cast<float>(i)
              / static_cast<float>(pitchHistorySize - 1);

        const float y = graph.getBottom()
            - normalizedPitch * graph.getHeight();

        if (!traceStarted)
        {
            livePitchTrace.startNewSubPath(x, y);
            traceStarted = true;
        }
        else
        {
            livePitchTrace.lineTo(x, y);
        }

        // Visible markers ensure isolated valid samples are still displayed.
        pitchMarkerGlows.addEllipse(x - 5.0f, y - 5.0f, 10.0f, 10.0f);
        pitchMarkers.addEllipse(x - 2.2f, y - 2.2f, 4.4f, 4.4f);
    }

    // Keep all pitch graphics inside the monitor display.
    g.saveState();
    g.reduceClipRegion(graph.toNearestInt());

    g.setColour(cyan.withAlpha(0.16f));
    g.strokePath(livePitchTrace, juce::PathStrokeType(9.0f));
    g.fillPath(pitchMarkerGlows);

    g.setColour(cyan);
    g.strokePath(livePitchTrace, juce::PathStrokeType(2.5f));
    g.fillPath(pitchMarkers);

    g.restoreState();

    g.setColour(juce::Colour(0xffffd078));
    g.setFont(juce::Font(15.0f, juce::Font::bold));
    g.drawText("PITCH TRACKING", 730, 354, 180, 25,
               juce::Justification::centredRight);

    // Piano keyboard frame
    drawMetalBorder(g, {143.0f, 408.0f, 675.0f, 112.0f}, 9.0f);

    const float keyboardX = 148.0f;
    const float keyboardY = 413.0f;
    const float keyboardWidth = 665.0f;
    const float keyboardHeight = 102.0f;
    const float whiteKeyWidth = keyboardWidth / 14.0f;

    g.setColour(juce::Colour(0xffa18d70));
    g.fillRoundedRectangle(
        keyboardX, keyboardY,
        keyboardWidth, keyboardHeight, 4.0f);

    // Fourteen white keys: two octaves
    for (int i = 0; i < 14; ++i)
    {
        juce::Rectangle<float> key(
            keyboardX + i * whiteKeyWidth + 1.0f,
            keyboardY + 1.0f,
            whiteKeyWidth - 2.0f,
            keyboardHeight - 3.0f);

        juce::ColourGradient keyGradient(
            juce::Colour(0xffffffff), key.getX(), key.getY(),
            juce::Colour(0xffe7ddce), key.getX(), key.getBottom(),
            false);

        g.setGradientFill(keyGradient);
        g.fillRoundedRectangle(key, 2.0f);

        g.setColour(juce::Colour(0xffb3a58f));
        g.drawRoundedRectangle(key, 2.0f, 0.7f);

        static const char* whiteNoteNames[] =
        {
            "C", "D", "E", "F", "G", "A", "B"
        };

        g.setColour(juce::Colour(0xff493a29));
        g.setFont(juce::Font(10.0f, juce::Font::bold));
        g.drawText(
            whiteNoteNames[i % 7],
            key.withY(key.getBottom() - 19.0f).withHeight(15.0f),
            juce::Justification::centred);
    }

    // Black keys in the two-octave pattern
    const int blackKeyPositions[] = {0, 1, 3, 4, 5, 7, 8, 10, 11, 12};

    juce::ColourGradient blackGradient(
        juce::Colour(0xff343638), 0.0f, keyboardY,
        juce::Colour(0xff080a0c), 0.0f,
        keyboardY + 61.0f, false);

    for (int position : blackKeyPositions)
    {
        const float x = keyboardX
            + (position + 1) * whiteKeyWidth
            - whiteKeyWidth * 0.32f;

        g.setGradientFill(blackGradient);
        g.fillRoundedRectangle(
            x, keyboardY, whiteKeyWidth * 0.64f, 62.0f, 3.0f);

        g.setColour(juce::Colour(0xff555555));
        g.drawRoundedRectangle(
            x, keyboardY, whiteKeyWidth * 0.64f, 62.0f, 3.0f, 1.0f);

        static const char* blackNoteNames[] =
        {
            "C#", "D#", "", "F#", "G#", "A#", ""
        };

        g.setColour(juce::Colour(0xfff4eee5));
        g.setFont(juce::Font(8.0f, juce::Font::bold));
        g.drawText(
            blackNoteNames[position % 7],
            juce::Rectangle<float>(
                x + 1.0f, keyboardY + 43.0f,
                whiteKeyWidth * 0.64f - 2.0f, 13.0f),
            juce::Justification::centred);
    }

    // Tuning controls divider and heading
    drawMetalBorder(g, {24.0f, 535.0f, 215.0f, 27.0f}, 10.0f);

    g.setColour(juce::Colour(0xff4b351c));
    g.setFont(juce::Font(19.0f, juce::Font::bold));
    g.drawText("TUNING CONTROLS", 32, 535, 200, 27,
               juce::Justification::centred);

    g.setColour(gold);
    g.fillRect(239.0f, 547.0f, 696.0f, 2.0f);

    // Six recessed metallic knob-value windows
    for (int i = 0; i < 6; ++i)
    {
        const float x = 37.0f + i * 146.0f + 15.0f;
        const juce::Rectangle<float> panel(x, 696.0f, 88.0f, 36.0f);

        g.setColour(juce::Colour(0x55000000));
        g.fillRoundedRectangle(panel.translated(0.0f, 2.0f), 5.0f);

        juce::ColourGradient metalEdge(
            juce::Colour(0xffffe8b4), x, 696.0f,
            juce::Colour(0xff79501f), x, 732.0f, false);
        metalEdge.addColour(0.45, juce::Colour(0xffc99a50));

        g.setGradientFill(metalEdge);
        g.fillRoundedRectangle(panel, 5.0f);

        g.setColour(juce::Colour(0xff171719));
        g.fillRoundedRectangle(panel.reduced(2.0f), 3.5f);

        g.setColour(juce::Colour(0xff51402a));
        g.drawRoundedRectangle(panel.reduced(3.0f), 3.0f, 0.8f);

        g.setColour(juce::Colours::white.withAlpha(0.20f));
        g.drawLine(x + 7.0f, 698.5f, x + 81.0f, 698.5f, 0.8f);
    }

    // Lower chassis highlight
    g.setColour(juce::Colour(0xff987344));
    g.drawRoundedRectangle(
        12.0f, 746.0f, 936.0f, 7.0f, 3.0f, 1.0f);
}

void PJESTuneAudioProcessorEditor::resized()
{
    const float sx = static_cast<float>(getWidth()) / designWidth;
    const float sy = static_cast<float>(getHeight()) / designHeight;

    auto scaledBounds = [sx, sy](float x, float y, float w, float h)
    {
        return juce::Rectangle<int>(
            juce::roundToInt(x * sx),
            juce::roundToInt(y * sy),
            juce::roundToInt(w * sx),
            juce::roundToInt(h * sy));
    };

    titleLabel.setBounds(scaledBounds(280, 51, 400, 57));
    subtitleLabel.setBounds(scaledBounds(260, 108, 440, 31));

    pitchLabel.setBounds(scaledBounds(48, 219, 172, 29));
    pitchValueLabel.setBounds(scaledBounds(48, 254, 172, 59));
    frequencyValueLabel.setBounds(scaledBounds(48, 319, 172, 31));

    keyLabel.setBounds(scaledBounds(25, 420, 105, 27));
    keySelector.setBounds(scaledBounds(25, 449, 105, 42));

    scaleLabel.setBounds(scaledBounds(830, 420, 105, 27));
    scaleSelector.setBounds(scaledBounds(830, 449, 105, 42));

    engineButton.setBounds(scaledBounds(700, 72, 125, 45));
    formantButton.setBounds(scaledBounds(834, 72, 99, 45));

    juce::Slider* knobs[] = {
        &speedSlider, &strengthSlider, &humanizeSlider,
        &sustainSlider, &shiftSlider, &mixSlider
    };

    const float knobWidth = 118.0f;
    const float knobGap = 28.0f;
    const float firstX = 37.0f;

    for (int i = 0; i < 6; ++i)
    {
        const float x = firstX + i * (knobWidth + knobGap);

        knobs[i]->setBounds(
            scaledBounds(x, 565, knobWidth, 101));

        knobNameLabels[i].setBounds(
            scaledBounds(x, 665, knobWidth, 26));

        knobValueLabels[i].setBounds(
            scaledBounds(x + 15.0f, 696, 88.0f, 36.0f));
    }
}

void PJESTuneAudioProcessorEditor::timerCallback()
{
    const float frequency = audioProcessor.getDetectedFrequencyHz();
    const float confidence = audioProcessor.getPitchConfidence();
    const bool voiced = audioProcessor.isPitchVoiced();

    const bool validPitch =
        voiced && frequency > 0.0f
        && std::isfinite(frequency) && confidence >= 0.25f;

    pitchHistoryValid[static_cast<size_t>(pitchHistoryPosition)] =
        validPitch;

    if (validPitch)
    {
        pitchHistory[static_cast<size_t>(pitchHistoryPosition)] =
            69.0f + 12.0f * std::log2(frequency / 440.0f);
    }

    pitchHistoryPosition =
        (pitchHistoryPosition + 1) % pitchHistorySize;

    if (!validPitch)
    {
        pitchValueLabel.setText("--", juce::dontSendNotification);
        frequencyValueLabel.setText("-- Hz", juce::dontSendNotification);
        repaint();
        return;
    }

    static const char* noteNames[] =
    {
        "C", "C#", "D", "D#", "E", "F",
        "F#", "G", "G#", "A", "A#", "B"
    };

    const float midiNote =
        69.0f + 12.0f * std::log2(frequency / 440.0f);

    const int nearestNote = juce::roundToInt(midiNote);
    const int noteIndex = (nearestNote % 12 + 12) % 12;
    const int octave = nearestNote / 12 - 1;

    const juce::String noteText =
        juce::String(noteNames[noteIndex])
        + juce::String(octave);

    pitchValueLabel.setText(noteText, juce::dontSendNotification);
    frequencyValueLabel.setText(
        juce::String(frequency, 1) + " Hz",
        juce::dontSendNotification);

    repaint();
}
