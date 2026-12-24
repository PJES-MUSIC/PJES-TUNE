#pragma once

#include <juce_core/juce_core.h>
#include <cmath>

class PJESCorrectionController
{
public:
    PJESCorrectionController() = default;
    void prepare(double sampleRate);
    void reset();

    float process(
        float requestedCorrectionSemitones,
        bool voiced,
        float speed,
        float strength,
        float humanize,
        float sustain,
        int samplesInBlock);

    float getCurrentCorrection() const
    {
        return currentCorrection;
    }

private:
    double currentSampleRate = 44100.0;

    float currentCorrection = 0.0f;
    float heldCorrection = 0.0f;
    float noteStability = 0.0f;

    int stableNoteSamples = 0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(
        PJESCorrectionController)
};
