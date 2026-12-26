#pragma once

#include <juce_audio_basics/juce_audio_basics.h>
#include <vector>

class PJESPitchDetector
{
public:
    struct Result
    {
        float frequencyHz = 0.0f;
        float confidence = 0.0f;
        bool voiced = false;
    };

    PJESPitchDetector() = default;

    void prepare(double sampleRate, int maximumBlockSize);
    void reset();

    Result process(const juce::AudioBuffer<float>& buffer);

private:
    void analyse();

    double currentSampleRate = 44100.0;

    int decimationFactor = 4;
    int writePosition = 0;
    int samplesSinceAnalysis = 0;
    int samplesWritten = 0;
    int decimationCount = 0;
    int decimationChannel = -1;
    float decimationAccumulator = 0.0f;

    std::vector<float> analysisBuffer;
    std::vector<float> differenceBuffer;
    std::vector<float> cumulativeMeanBuffer;

    Result latestResult;

    static constexpr int analysisSize = 2048;
    static constexpr int minimumLag = 8;
    static constexpr int maximumLag = 400;
    static constexpr int analysisInterval = 240;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(PJESPitchDetector)
};
