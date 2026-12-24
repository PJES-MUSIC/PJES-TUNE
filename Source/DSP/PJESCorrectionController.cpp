#include "PJESCorrectionController.h"

void PJESCorrectionController::prepare(double sampleRate)
{
    currentSampleRate = juce::jmax(1.0, sampleRate);
    reset();
}

void PJESCorrectionController::reset()
{
    currentCorrection = 0.0f;
    heldCorrection = 0.0f;
    noteStability = 0.0f;
    stableNoteSamples = 0;
}

float PJESCorrectionController::process(
    float requestedCorrectionSemitones,
    bool voiced,
    float speed,
    float strength,
    float humanize,
    float sustain,
    int samplesInBlock)
{
    samplesInBlock = juce::jmax(1, samplesInBlock);
    speed = juce::jlimit(0.0f, 100.0f, speed);
    strength = juce::jlimit(0.0f, 100.0f, strength);
    humanize = juce::jlimit(0.0f, 100.0f, humanize);
    sustain = juce::jlimit(0.0f, 100.0f, sustain);

    if (!voiced || !std::isfinite(requestedCorrectionSemitones))
    {
        stableNoteSamples = 0;
        noteStability = 0.0f;

        const float releaseTimeSeconds = 0.035f;
        const float coefficient = std::exp(
            -1.0f / static_cast<float>(
                currentSampleRate * releaseTimeSeconds / samplesInBlock));

        currentCorrection *= coefficient;

        if (std::abs(currentCorrection) < 0.0001f)
            currentCorrection = 0.0f;

        heldCorrection = currentCorrection;
        return currentCorrection;
    }

    const float strengthAmount = strength * 0.01f;
    const float humanizeAmount = humanize * 0.01f;
    const float sustainAmount = sustain * 0.01f;

    const float humanizeFactor =
        1.0f - (humanizeAmount * 0.45f);

    float targetCorrection =
        requestedCorrectionSemitones
        * strengthAmount
        * humanizeFactor;

    targetCorrection = juce::jlimit(
        -12.0f, 12.0f, targetCorrection);

    const float stabilityTime =
        0.05f + (sustainAmount * 0.95f);

    const int requiredStableSamples = juce::jmax(
        1, static_cast<int>(currentSampleRate * stabilityTime));

    if (std::abs(targetCorrection - heldCorrection) < 0.08f)
        stableNoteSamples = juce::jmin(
            stableNoteSamples + samplesInBlock,
            requiredStableSamples);
    else
        stableNoteSamples = 0;

    heldCorrection = targetCorrection;

    noteStability = juce::jlimit(
        0.0f, 1.0f,
        static_cast<float>(stableNoteSamples)
        / static_cast<float>(
            juce::jmax(1, requiredStableSamples)));

    const float sustainFactor =
        1.0f - (noteStability * sustainAmount * 0.25f);

    targetCorrection *= sustainFactor;

    const float responseTimeMs =
        80.0f - (speed * 0.72f);

    const float responseTimeSeconds =
        juce::jmax(0.008f, responseTimeMs * 0.001f);

    const float coefficient = std::exp(
        -1.0f / static_cast<float>(
            currentSampleRate * responseTimeSeconds / samplesInBlock));

    currentCorrection +=
        (targetCorrection - currentCorrection)
        * (1.0f - coefficient);

    return currentCorrection;
}
