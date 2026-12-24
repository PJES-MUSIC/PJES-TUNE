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
    pitchDetector.prepare(sampleRate, samplesPerBlock);
    correctionController.prepare(sampleRate);
    pitchShifter.prepare(
        sampleRate, samplesPerBlock, getTotalNumOutputChannels());

    dryBuffer.setSize(
        getTotalNumOutputChannels(),
        samplesPerBlock,
        false, false, true);
    dryBuffer.clear();

    detectedFrequencyHz.store(0.0f, std::memory_order_relaxed);
    pitchConfidence.store(0.0f, std::memory_order_relaxed);
    pitchVoiced.store(false, std::memory_order_relaxed);
    targetMidiNote.store(-1, std::memory_order_relaxed);
    correctionSemitones.store(0.0f, std::memory_order_relaxed);
    appliedCorrectionSemitones.store(0.0f, std::memory_order_relaxed);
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

    // Analyse the incoming vocal without changing the audio.
    const auto pitch = pitchDetector.process(buffer);

    detectedFrequencyHz.store(
        pitch.frequencyHz, std::memory_order_relaxed);

    pitchConfidence.store(
        pitch.confidence, std::memory_order_relaxed);

    pitchVoiced.store(
        pitch.voiced, std::memory_order_relaxed);

    if (pitch.voiced && pitch.frequencyHz > 0.0f)
    {
        const int keyIndex = static_cast<int>(
            parameters.getRawParameterValue("KEY")->load());

        const int scaleIndex = static_cast<int>(
            parameters.getRawParameterValue("SCALE")->load());

        const auto mappedPitch = noteMapper.mapNote(
            pitch.frequencyHz, keyIndex, scaleIndex);

        targetMidiNote.store(
            mappedPitch.valid ? mappedPitch.targetMidiNote : -1,
            std::memory_order_relaxed);

        correctionSemitones.store(
            mappedPitch.valid ? mappedPitch.correctionSemitones : 0.0f,
            std::memory_order_relaxed);
    }
    else
    {
        targetMidiNote.store(-1, std::memory_order_relaxed);
        correctionSemitones.store(0.0f, std::memory_order_relaxed);
    }

    const float speed = parameters.getRawParameterValue("SPEED")->load();
    const float strength = parameters.getRawParameterValue("STRENGTH")->load();
    const float humanize = parameters.getRawParameterValue("HUMANIZE")->load();
    const float sustain = parameters.getRawParameterValue("SUSTAIN")->load();

    const float appliedCorrection = correctionController.process(
        correctionSemitones.load(std::memory_order_relaxed),
        pitch.voiced,
        speed,
        strength,
        humanize,
        sustain,
        buffer.getNumSamples());

    appliedCorrectionSemitones.store(
        appliedCorrection, std::memory_order_relaxed);

    const bool engineEnabled =
        parameters.getRawParameterValue("ENGINE_ENABLED")->load() > 0.5f;

    const int numSamples = buffer.getNumSamples();
    const int numChannels = buffer.getNumChannels();

    // Keep the original signal available for the MIX control.
    // Never resize buffers inside the audio callback.
    if (engineEnabled
        && numSamples > 0
        && numSamples <= dryBuffer.getNumSamples()
        && numChannels <= dryBuffer.getNumChannels())
    {
        for (int channel = 0; channel < numChannels; ++channel)
            dryBuffer.copyFrom(
                channel, 0, buffer, channel, 0, numSamples);

        const float manualShift =
            parameters.getRawParameterValue("SHIFT")->load();

        const float totalShift = juce::jlimit(
            -12.0f, 12.0f, appliedCorrection + manualShift);

        pitchShifter.process(buffer, totalShift);

        const float wetAmount = juce::jlimit(
            0.0f, 1.0f,
            parameters.getRawParameterValue("MIX")->load() / 100.0f);

        const float dryAmount = 1.0f - wetAmount;

        for (int channel = 0; channel < numChannels; ++channel)
        {
            auto* output = buffer.getWritePointer(channel);
            const auto* dry = dryBuffer.getReadPointer(channel);

            for (int sample = 0; sample < numSamples; ++sample)
                output[sample] =
                    dry[sample] * dryAmount
                    + output[sample] * wetAmount;
        }
    }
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
