#include "PJESPitchDetector.h"

#include <algorithm>
#include <cmath>

void PJESPitchDetector::prepare(double sampleRate, int maximumBlockSize)
{
    juce::ignoreUnused(maximumBlockSize);

    currentSampleRate = juce::jmax(1.0, sampleRate);

    // Keep the analysis rate near 12 kHz across common DAW sample rates.
    decimationFactor = juce::jmax(
        1, static_cast<int>(std::ceil(currentSampleRate / 12000.0)));

    analysisBuffer.assign(analysisSize, 0.0f);
    differenceBuffer.assign(maximumLag + 1, 0.0f);
    cumulativeMeanBuffer.assign(maximumLag + 1, 1.0f);

    reset();
}

void PJESPitchDetector::reset()
{
    std::fill(analysisBuffer.begin(), analysisBuffer.end(), 0.0f);
    std::fill(differenceBuffer.begin(), differenceBuffer.end(), 0.0f);
    std::fill(cumulativeMeanBuffer.begin(), cumulativeMeanBuffer.end(), 1.0f);

    writePosition = 0;
    samplesSinceAnalysis = 0;
    samplesWritten = 0;
    decimationCount = 0;
    decimationChannel = -1;
    decimationAccumulator = 0.0f;

    latestResult = {};
}

PJESPitchDetector::Result
PJESPitchDetector::process(const juce::AudioBuffer<float>& buffer)
{
    const int channels = buffer.getNumChannels();
    const int numSamples = buffer.getNumSamples();

    if (channels == 0 || analysisBuffer.size() != analysisSize)
        return latestResult;

    // Analyse the strongest input channel instead of averaging channels.
    // This avoids cancellation when stereo vocal channels are out of phase.
    int strongestChannel = 0;
    double strongestChannelEnergy = -1.0;

    for (int channel = 0; channel < channels; ++channel)
    {
        double channelEnergy = 0.0;

        for (int sample = 0; sample < numSamples; ++sample)
        {
            const double value = buffer.getSample(channel, sample);
            channelEnergy += value * value;
        }

        if (channelEnergy > strongestChannelEnergy)
        {
            strongestChannelEnergy = channelEnergy;
            strongestChannel = channel;
        }
    }

    // Never combine a partial decimation group from different channels.
    if (decimationCount > 0 && decimationChannel != strongestChannel)
    {
        decimationCount = 0;
        decimationAccumulator = 0.0f;
    }

    decimationChannel = strongestChannel;

    for (int sample = 0; sample < numSamples; ++sample)
    {
        const float monoSample =
            buffer.getSample(strongestChannel, sample);

        decimationAccumulator += monoSample;
        ++decimationCount;

        if (decimationCount >= decimationFactor)
        {
            const float decimatedSample =
                decimationAccumulator / static_cast<float>(decimationFactor);

            analysisBuffer[static_cast<size_t>(writePosition)] = decimatedSample;

            writePosition = (writePosition + 1) % analysisSize;
            samplesWritten = juce::jmin(samplesWritten + 1, analysisSize);

            decimationAccumulator = 0.0f;
            decimationCount = 0;

            ++samplesSinceAnalysis;

            if (samplesWritten == analysisSize
                && samplesSinceAnalysis >= analysisInterval)
            {
                samplesSinceAnalysis = 0;
                analyse();
            }
        }
    }

    return latestResult;
}

void PJESPitchDetector::analyse()
{
    constexpr int comparisonLength = analysisSize - maximumLag;

    double signalEnergy = 0.0;

    for (int i = 0; i < analysisSize; ++i)
    {
        const int index = (writePosition + i) % analysisSize;
        const float sample = analysisBuffer[static_cast<size_t>(index)];

        signalEnergy += static_cast<double>(sample) * sample;
    }

    const float rms = static_cast<float>(
        std::sqrt(signalEnergy / static_cast<double>(analysisSize)));

    if (rms < 0.00001f)
    {
        latestResult = {};
        return;
    }

    differenceBuffer[0] = 0.0f;
    cumulativeMeanBuffer[0] = 1.0f;

    double runningDifference = 0.0;

    for (int lag = 1; lag <= maximumLag; ++lag)
    {
        double difference = 0.0;

        for (int i = 0; i < comparisonLength; ++i)
        {
            const int indexA = (writePosition + i) % analysisSize;
            const int indexB =
                (writePosition + i + lag) % analysisSize;

            const float a = analysisBuffer[static_cast<size_t>(indexA)];
            const float b = analysisBuffer[static_cast<size_t>(indexB)];

            const double delta = static_cast<double>(a) - b;
            difference += delta * delta;
        }

        differenceBuffer[static_cast<size_t>(lag)] =
            static_cast<float>(difference);

        runningDifference += difference;

        cumulativeMeanBuffer[static_cast<size_t>(lag)] =
            runningDifference > 0.0
                ? static_cast<float>(
                    difference * static_cast<double>(lag) / runningDifference)
                : 1.0f;
    }

    constexpr float yinThreshold = 0.15f;
    constexpr float maximumAcceptedDifference = 0.35f;

    int bestLag = -1;

    for (int lag = minimumLag; lag < maximumLag; ++lag)
    {
        const float value = cumulativeMeanBuffer[static_cast<size_t>(lag)];

        if (value < yinThreshold)
        {
            bestLag = lag;

            while (bestLag + 1 < maximumLag
                   && cumulativeMeanBuffer[static_cast<size_t>(bestLag + 1)]
                       < cumulativeMeanBuffer[static_cast<size_t>(bestLag)])
            {
                ++bestLag;
            }

            break;
        }
    }

    if (bestLag < 0)
    {
        latestResult = {};
        return;
    }

    const float minimumDifference =
        cumulativeMeanBuffer[static_cast<size_t>(bestLag)];

    if (minimumDifference > maximumAcceptedDifference)
    {
        latestResult = {};
        return;
    }

    float refinedLag = static_cast<float>(bestLag);

    if (bestLag > minimumLag && bestLag < maximumLag)
    {
        const float left =
            cumulativeMeanBuffer[static_cast<size_t>(bestLag - 1)];

        const float centre =
            cumulativeMeanBuffer[static_cast<size_t>(bestLag)];

        const float right =
            cumulativeMeanBuffer[static_cast<size_t>(bestLag + 1)];

        const float denominator = left - 2.0f * centre + right;

        if (std::abs(denominator) > 0.000001f)
        {
            const float offset =
                0.5f * (left - right) / denominator;

            refinedLag += juce::jlimit(-0.5f, 0.5f, offset);
        }
    }

    const double analysisSampleRate =
        currentSampleRate / static_cast<double>(decimationFactor);

    const float frequency =
        static_cast<float>(analysisSampleRate / refinedLag);

    if (!std::isfinite(frequency) || frequency <= 0.0f)
    {
        latestResult = {};
        return;
    }

    latestResult.frequencyHz = frequency;
    latestResult.confidence =
        juce::jlimit(0.0f, 1.0f, 1.0f - minimumDifference);
    latestResult.voiced = true;
}
