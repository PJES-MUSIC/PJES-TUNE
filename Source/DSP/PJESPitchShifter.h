#pragma once

#include <juce_dsp/juce_dsp.h>
#include <vector>

class PJESPitchShifter
{
public:
    PJESPitchShifter();

    void prepare(
        double sampleRate,
        int maximumBlockSize,
        int numberOfChannels);

    void reset();

    void process(
        juce::AudioBuffer<float>& buffer,
        float pitchShiftSemitones);

    int getLatencySamples() const
    {
        return fftSize;
    }

private:
    static constexpr int fftOrder = 11;
    static constexpr int fftSize = 1 << fftOrder;
    static constexpr int overlapFactor = 4;
    static constexpr int hopSize = fftSize / overlapFactor;
    static constexpr int numberOfBins = fftSize / 2 + 1;

    struct ChannelState
    {
        std::vector<float> inputFifo;
        std::vector<float> outputFifo;
        std::vector<float> fftData;
        std::vector<float> lastPhase;
        std::vector<float> sumPhase;
        std::vector<float> analysisMagnitude;
        std::vector<float> analysisFrequency;
        std::vector<float> synthesisMagnitude;
        std::vector<float> synthesisFrequency;
        std::vector<float> overlapBuffer;

        int inputPosition = 0;
        int outputPosition = 0;
        int samplesUntilNextHop = hopSize;
        bool phaseInitialized = false;
    };

    void processChannel(
        ChannelState& state,
        float* channelData,
        int numSamples,
        float pitchRatio);

    void processFrame(
        ChannelState& state,
        float pitchRatio);

    double currentSampleRate = 44100.0;

    juce::dsp::FFT fft { fftOrder };

    juce::dsp::WindowingFunction<float> window {
        fftSize,
        juce::dsp::WindowingFunction<float>::hann,
        false
    };

    std::vector<ChannelState> channelStates;

    float currentPitchRatio = 1.0f;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(PJESPitchShifter)
};
