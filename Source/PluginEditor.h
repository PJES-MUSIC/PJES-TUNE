#pragma once

#include "PluginProcessor.h"
#include "UI/PJESTuneLookAndFeel.h"

#include <array>

class PJESTuneAudioProcessorEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit PJESTuneAudioProcessorEditor(PJESTuneAudioProcessor&);
    ~PJESTuneAudioProcessorEditor() override = default;

    void paint(juce::Graphics&) override;
    void resized() override;
    void timerCallback() override;

private:
    PJESTuneAudioProcessor& audioProcessor;

    juce::Label titleLabel;
    juce::Label subtitleLabel;
    juce::Label pitchLabel;
    juce::Label pitchValueLabel;
    juce::Label frequencyValueLabel;

    static constexpr int pitchHistorySize = 120;
    std::array<float, pitchHistorySize> pitchHistory {};
    std::array<bool, pitchHistorySize> pitchHistoryValid {};
    int pitchHistoryPosition = 0;

    juce::Label keyLabel;
    juce::Label scaleLabel;

    PJESTuneLookAndFeel knobLookAndFeel;

    juce::Slider speedSlider;
    juce::Slider strengthSlider;
    juce::Slider humanizeSlider;
    juce::Slider sustainSlider;
    juce::Slider shiftSlider;
    juce::Slider mixSlider;

    juce::Label knobNameLabels[6];
    juce::Label knobValueLabels[6];

    juce::ComboBox keySelector;
    juce::ComboBox scaleSelector;

    juce::ToggleButton engineButton;
    juce::ToggleButton formantButton;

    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment>
        speedAttachment, strengthAttachment, humanizeAttachment,
        sustainAttachment, shiftAttachment, mixAttachment;

    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment>
        keyAttachment, scaleAttachment;

    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment>
        engineAttachment, formantAttachment;

    void configureKnob(juce::Slider&, const juce::String&);
    void configureLabel(juce::Label&, const juce::String&);

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(
        PJESTuneAudioProcessorEditor)
};
