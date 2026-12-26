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

    const float blockSamples =
        static_cast<float>(samplesInBlock);

    if (!voiced || !std::isfinite(requestedCorrectionSemitones))
    {
        stableNoteSamples = 0;
        noteStability = 0.0f;

        constexpr float releaseTimeSeconds = 0.035f;

        const float coefficient = std::exp(
            -blockSamples
            / static_cast<float>(
                currentSampleRate * releaseTimeSeconds));

        currentCorrection *= coefficient;

        if (std::abs(currentCorrection) < 0.0001f)
            currentCorrection = 0.0f;

        heldCorrection = currentCorrection;
        return currentCorrection;
    }

    // Strength controls the actual amount of pitch correction.
    // Humanize and Sustain no longer reduce correction depth.
    float targetCorrection =
        requestedCorrectionSemitones * (strength * 0.01f);

    targetCorrection = juce::jlimit(
        -12.0f, 12.0f, targetCorrection);

    // Track note stability without reducing the tuning amount.
    const float sustainAmount = sustain * 0.01f;

    const float stabilityTime =
        0.05f + (sustainAmount * 0.95f);

    const int requiredStableSamples = juce::jmax(
        1,
        static_cast<int>(
            currentSampleRate * stabilityTime));

    if (std::abs(targetCorrection - heldCorrection) < 0.08f)
    {
        stableNoteSamples = juce::jmin(
            stableNoteSamples + samplesInBlock,
            requiredStableSamples);
    }
    else
    {
        stableNoteSamples = 0;
    }

    heldCorrection = targetCorrection;

    noteStability = juce::jlimit(
        0.0f,
        1.0f,
        static_cast<float>(stableNoteSamples)
        / static_cast<float>(requiredStableSamples));

    // Higher SPEED means faster pitch correction.
    // HUMANIZE and SUSTAIN soften the response without
    // reducing the final correction amount.
    const float speedAmount = speed * 0.01f;
    const float humanizeAmount = humanize * 0.01f;

    const float baseResponseMs =
        65.0f - (speedAmount * 63.5f);

    const float humanizeFactor =
        1.0f + (humanizeAmount * 1.5f);

    const float sustainFactor =
        1.0f + (sustainAmount * 0.5f);

    const float responseTimeSeconds =
        juce::jmax(
            0.0015f,
            baseResponseMs
            * humanizeFactor
            * sustainFactor
            * 0.001f);

    const float coefficient = std::exp(
        -blockSamples
        / static_cast<float>(
            currentSampleRate * responseTimeSeconds));

    currentCorrection +=
        (targetCorrection - currentCorrection)
        * (1.0f - coefficient);

    return currentCorrection;
}
