#include "PluginProcessor.h"
#include "PluginEditor.h"

PJESTuneAudioProcessor::PJESTuneAudioProcessor()
    : AudioProcessor(BusesProperties()
        .withInput("Input", juce::AudioChannelSet::stereo(), true)
        .withOutput("Output", juce::AudioChannelSet::stereo(), true)),
      parameters(*this, nullptr, "PJES_TUNE_PARAMETERS",
                 createParameterLayout())
{
}

juce::AudioProcessorValueTreeState::ParameterLayout
PJESTuneAudioProcessor::createParameterLayout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout layout;

    using FloatParameter = juce::AudioParameterFloat;

    layout.add(std::make_unique<FloatParameter>(
        juce::ParameterID{"SPEED", 1},
        "Speed",
        juce::NormalisableRange<float>(0.0f, 100.0f, 0.1f),
        15.0f));

    layout.add(std::make_unique<FloatParameter>(
        juce::ParameterID{"STRENGTH", 1},
        "Strength",
        juce::NormalisableRange<float>(0.0f, 100.0f, 0.1f),
        100.0f));

    layout.add(std::make_unique<FloatParameter>(
        juce::ParameterID{"HUMANIZE", 1},
        "Humanize",
        juce::NormalisableRange<float>(0.0f, 100.0f, 0.1f),
        35.0f));

    layout.add(std::make_unique<FloatParameter>(
        juce::ParameterID{"SUSTAIN", 1},
        "Sustain",
        juce::NormalisableRange<float>(0.0f, 100.0f, 0.1f),
        25.0f));

    layout.add(std::make_unique<juce::AudioParameterBool>(
        juce::ParameterID{"FORMANT", 1},
        "Formant",
        true));

    layout.add(std::make_unique<juce::AudioParameterInt>(
        juce::ParameterID{"SHIFT", 1},
        "Shift",
        -12, 12, 0));

    layout.add(std::make_unique<FloatParameter>(
        juce::ParameterID{"MIX", 1},
        "Mix",
        juce::NormalisableRange<float>(0.0f, 100.0f, 0.1f),
        100.0f));

    layout.add(std::make_unique<juce::AudioParameterBool>(
        juce::ParameterID{"ENGINE_ENABLED", 1},
        "Engine",
        true));

    layout.add(std::make_unique<juce::AudioParameterChoice>(
        juce::ParameterID{"KEY", 1},
        "Key",
        juce::StringArray{
            "C", "C#", "D", "D#", "E", "F",
            "F#", "G", "G#", "A", "A#", "B"
        },
        9));

    layout.add(std::make_unique<juce::AudioParameterChoice>(
        juce::ParameterID{"SCALE", 1},
        "Scale",
        juce::StringArray{
            "Chromatic", "Major", "Minor",
            "Harmonic Minor", "Melodic Minor",
            "Major Pentatonic", "Minor Pentatonic"
        },
        2));

    return layout;
}

void PJESTuneAudioProcessor::prepareToPlay(
    double sampleRate, int samplesPerBlock)
{
    juce::ignoreUnused(sampleRate, samplesPerBlock);
}

void PJESTuneAudioProcessor::releaseResources()
{
}

void PJESTuneAudioProcessor::processBlock(
    juce::AudioBuffer<float>& buffer,
    juce::MidiBuffer& midiMessages)
{
    juce::ScopedNoDenormals noDenormals;
    juce::ignoreUnused(midiMessages);

    const int inputChannels = getTotalNumInputChannels();
    const int outputChannels = getTotalNumOutputChannels();

    for (int channel = inputChannels;
         channel < outputChannels; ++channel)
    {
        buffer.clear(channel, 0, buffer.getNumSamples());
    }

    // Initial pass-through processor.
    // Pitch correction DSP will be implemented in separate modules.
}

juce::AudioProcessorEditor*
PJESTuneAudioProcessor::createEditor()
{
    return new PJESTuneAudioProcessorEditor(*this);
}

void PJESTuneAudioProcessor::getStateInformation(
    juce::MemoryBlock& destData)
{
    auto state = parameters.copyState();
    std::unique_ptr<juce::XmlElement> xml(state.createXml());

    copyXmlToBinary(*xml, destData);
}

void PJESTuneAudioProcessor::setStateInformation(
    const void* data, int sizeInBytes)
{
    std::unique_ptr<juce::XmlElement> xml(
        getXmlFromBinary(data, sizeInBytes));

    if (xml != nullptr &&
        xml->hasTagName(parameters.state.getType()))
    {
        parameters.replaceState(
            juce::ValueTree::fromXml(*xml));
    }
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new PJESTuneAudioProcessor();
}
