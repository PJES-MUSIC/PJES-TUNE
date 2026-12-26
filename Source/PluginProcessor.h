#pragma once

#include <juce_audio_utils/juce_audio_utils.h>
#include "DSP/PJESPitchDetector.h"
#include "DSP/PJESNoteMapper.h"
#include "DSP/PJESCorrectionController.h"
#include "DSP/PJESPitchShifter.h"
#include <atomic>

class PJESTuneAudioProcessor : public juce::AudioProcessor
{
public:
    PJESTuneAudioProcessor();
    ~PJESTuneAudioProcessor() override = default;

    void prepareToPlay(double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;

    void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "PJES TUNE"; }

    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }

    double getTailLengthSeconds() const override { return 0.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram(int) override {}
    const juce::String getProgramName(int) override { return {}; }
    void changeProgramName(int, const juce::String&) override {}

    void getStateInformation(juce::MemoryBlock& destData) override;
    void setStateInformation(const void* data, int sizeInBytes) override;

    juce::AudioProcessorValueTreeState parameters;

    static juce::AudioProcessorValueTreeState::ParameterLayout
        createParameterLayout();

    float getDetectedFrequencyHz() const
    {
        return detectedFrequencyHz.load(std::memory_order_relaxed);
    }

    float getPitchConfidence() const
    {
        return pitchConfidence.load(std::memory_order_relaxed);
    }

    bool isPitchVoiced() const
    {
        return pitchVoiced.load(std::memory_order_relaxed);
    }

    int getTargetMidiNote() const
    {
        return targetMidiNote.load(std::memory_order_relaxed);
    }

    float getCorrectionSemitones() const
    {
        return correctionSemitones.load(std::memory_order_relaxed);
    }

    float getAppliedCorrectionSemitones() const
    {
        return appliedCorrectionSemitones.load(std::memory_order_relaxed);
    }

private:
    PJESPitchDetector pitchDetector;
    PJESNoteMapper noteMapper;
    PJESCorrectionController correctionController;
    PJESPitchShifter pitchShifter;
    juce::AudioBuffer<float> dryBuffer;
    juce::AudioBuffer<float> dryDelayBuffer;
    int dryDelayPosition = 0;

    std::atomic<float> detectedFrequencyHz { 0.0f };
    std::atomic<float> pitchConfidence { 0.0f };
    std::atomic<bool> pitchVoiced { false };
    std::atomic<int> targetMidiNote { -1 };
    std::atomic<float> correctionSemitones { 0.0f };
    std::atomic<float> appliedCorrectionSemitones { 0.0f };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(PJESTuneAudioProcessor)
};
