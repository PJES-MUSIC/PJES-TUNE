#include "PJESPitchShifter.h"

#include <algorithm>
#include <cmath>

PJESPitchShifter::PJESPitchShifter() = default;

void PJESPitchShifter::prepare(
    double sampleRate,
    int maximumBlockSize,
    int numberOfChannels)
{
    currentSampleRate = juce::jmax(1.0, sampleRate);
    juce::ignoreUnused(maximumBlockSize);

    channelStates.clear();
    channelStates.resize(
        juce::jlimit(1, 2, numberOfChannels));

    for (auto& state : channelStates)
    {
        state.inputFifo.assign(fftSize, 0.0f);
        state.outputFifo.assign(fftSize, 0.0f);
        state.fftData.assign(2 * fftSize, 0.0f);
        state.lastPhase.assign(numberOfBins, 0.0f);
        state.analysisPhase.assign(numberOfBins, 0.0f);
        state.mappedPhase.assign(numberOfBins, 0.0f);
        state.synthesisPhase.assign(numberOfBins, 0.0f);
        state.dominantMagnitude.assign(numberOfBins, 0.0f);
        state.peakForBin.assign(numberOfBins, -1);
        state.synthesisPhaseInitialized.assign(numberOfBins, 0);
        state.analysisMagnitude.assign(numberOfBins, 0.0f);
        state.analysisEnvelope.assign(numberOfBins, 0.0f);
        state.analysisFrequency.assign(numberOfBins, 0.0f);
        state.synthesisMagnitude.assign(numberOfBins, 0.0f);
        state.synthesisFrequency.assign(numberOfBins, 0.0f);

        state.inputPosition = 0;
        state.outputPosition = 0;
        state.samplesUntilNextHop = fftSize;
    }

    currentPitchRatio = 1.0f;
    reset();
}

void PJESPitchShifter::reset()
{
    for (auto& state : channelStates)
    {
        std::fill(state.inputFifo.begin(),
                  state.inputFifo.end(), 0.0f);
        std::fill(state.outputFifo.begin(),
                  state.outputFifo.end(), 0.0f);
        std::fill(state.fftData.begin(),
                  state.fftData.end(), 0.0f);
        std::fill(state.lastPhase.begin(),
                  state.lastPhase.end(), 0.0f);
        std::fill(state.analysisPhase.begin(),
                  state.analysisPhase.end(), 0.0f);
        std::fill(state.mappedPhase.begin(),
                  state.mappedPhase.end(), 0.0f);
        std::fill(state.synthesisPhase.begin(),
                  state.synthesisPhase.end(), 0.0f);
        std::fill(state.dominantMagnitude.begin(),
                  state.dominantMagnitude.end(), 0.0f);
        std::fill(state.peakForBin.begin(),
                  state.peakForBin.end(), -1);
        std::fill(state.synthesisPhaseInitialized.begin(),
                  state.synthesisPhaseInitialized.end(), 0);

        state.inputPosition = 0;
        state.outputPosition = 0;
        state.samplesUntilNextHop = fftSize;
        state.phaseInitialized = false;
    }

    currentPitchRatio = 1.0f;
}

void PJESPitchShifter::process(
    juce::AudioBuffer<float>& buffer,
    float pitchShiftSemitones,
    bool preserveFormants)
{
    if (channelStates.empty())
        return;

    if (!std::isfinite(pitchShiftSemitones))
        pitchShiftSemitones = 0.0f;

    pitchShiftSemitones =
        juce::jlimit(-12.0f, 12.0f, pitchShiftSemitones);

    const float targetRatio =
        std::pow(2.0f, pitchShiftSemitones / 12.0f);

    constexpr float ratioSmoothingTimeSeconds = 0.005f;
    const float smoothingCoefficient = 1.0f - std::exp(
        -static_cast<float>(buffer.getNumSamples())
        / static_cast<float>(
            currentSampleRate * ratioSmoothingTimeSeconds));

    currentPitchRatio +=
        (targetRatio - currentPitchRatio)
        * smoothingCoefficient;

    const int channelsToProcess =
        juce::jmin(buffer.getNumChannels(),
                   static_cast<int>(channelStates.size()));

    for (int channel = 0; channel < channelsToProcess; ++channel)
    {
        processChannel(
            channelStates[static_cast<size_t>(channel)],
            buffer.getWritePointer(channel),
            buffer.getNumSamples(),
            currentPitchRatio,
            preserveFormants);
    }
}

void PJESPitchShifter::processChannel(
    ChannelState& state,
    float* channelData,
    int numSamples,
    float pitchRatio,
    bool preserveFormants)
{
    for (int sample = 0; sample < numSamples; ++sample)
    {
        const float input = channelData[sample];

        state.inputFifo[
            static_cast<size_t>(state.inputPosition)] = input;

        channelData[sample] = state.outputFifo[
            static_cast<size_t>(state.outputPosition)];

        state.outputFifo[
            static_cast<size_t>(state.outputPosition)] = 0.0f;

        state.inputPosition =
            (state.inputPosition + 1) % fftSize;

        state.outputPosition =
            (state.outputPosition + 1) % fftSize;

        --state.samplesUntilNextHop;

        if (state.samplesUntilNextHop <= 0)
        {
            processFrame(state, pitchRatio, preserveFormants);
            state.samplesUntilNextHop = hopSize;
        }
    }
}

void PJESPitchShifter::processFrame(
    ChannelState& state,
    float pitchRatio,
    bool preserveFormants)
{
    auto& fftData = state.fftData;

    for (int i = 0; i < fftSize; ++i)
    {
        const int index =
            (state.inputPosition + i) % fftSize;

        fftData[static_cast<size_t>(i)] =
            state.inputFifo[static_cast<size_t>(index)];
    }

    window.multiplyWithWindowingTable(
        fftData.data(), fftSize);

    fft.performRealOnlyForwardTransform(
        fftData.data());

    const float expectedPhaseAdvance =
        2.0f * juce::MathConstants<float>::pi
        * static_cast<float>(hopSize)
        / static_cast<float>(fftSize);

    for (int bin = 0; bin < numberOfBins; ++bin)
    {
        // JUCE exposes real-only FFT results as interleaved complex bins.
        // DC and Nyquist have zero imaginary components.
        const float real =
            fftData[static_cast<size_t>(2 * bin)];

        const float imag =
            (bin == 0 || bin == fftSize / 2)
                ? 0.0f
                : fftData[static_cast<size_t>(2 * bin + 1)];

        const float magnitude =
            std::sqrt(real * real + imag * imag);

        const float phase = std::atan2(imag, real);

        float deviation = 0.0f;

        if (!state.phaseInitialized)
        {
            state.lastPhase[static_cast<size_t>(bin)] = phase;
        }
        else
        {
            float phaseDifference =
                phase - state.lastPhase[static_cast<size_t>(bin)];

            state.lastPhase[static_cast<size_t>(bin)] = phase;

            phaseDifference -=
                static_cast<float>(bin) * expectedPhaseAdvance;

            phaseDifference = std::remainder(
                phaseDifference,
                2.0f * juce::MathConstants<float>::pi);

            deviation = phaseDifference / expectedPhaseAdvance;
        }

        state.analysisPhase[static_cast<size_t>(bin)] = phase;

        state.analysisMagnitude[static_cast<size_t>(bin)] =
            magnitude;

        state.analysisFrequency[static_cast<size_t>(bin)] =
            (static_cast<float>(bin) + deviation)
            * static_cast<float>(currentSampleRate)
            / static_cast<float>(fftSize);
    }

    state.phaseInitialized = true;

    // Estimate the broad spectral envelope without audio-thread allocation.
    constexpr int envelopeRadius = 12;

    for (int bin = 0; bin < numberOfBins; ++bin)
    {
        const int firstBin = juce::jmax(0, bin - envelopeRadius);
        const int lastBin = juce::jmin(
            numberOfBins - 1, bin + envelopeRadius);

        float sum = 0.0f;

        for (int neighbour = firstBin; neighbour <= lastBin; ++neighbour)
            sum += state.analysisMagnitude[static_cast<size_t>(neighbour)];

        state.analysisEnvelope[static_cast<size_t>(bin)] =
            sum / static_cast<float>(lastBin - firstBin + 1);
    }

    std::fill(state.synthesisMagnitude.begin(),
              state.synthesisMagnitude.end(), 0.0f);

    std::fill(state.synthesisFrequency.begin(),
              state.synthesisFrequency.end(), 0.0f);

    std::fill(state.dominantMagnitude.begin(),
              state.dominantMagnitude.end(), 0.0f);

    for (int bin = 0; bin < numberOfBins; ++bin)
    {
        const float magnitude =
            state.analysisMagnitude[static_cast<size_t>(bin)];

        if (magnitude <= 1.0e-12f)
            continue;

        const float destinationPosition =
            static_cast<float>(bin) * pitchRatio;

        const int lowerBin =
            static_cast<int>(std::floor(destinationPosition));

        const float fraction =
            destinationPosition - static_cast<float>(lowerBin);

        const float sourceFrequency =
            state.analysisFrequency[static_cast<size_t>(bin)]
            * pitchRatio;

        float formantCompensation = 1.0f;

        if (preserveFormants)
        {
            const float sourceEnvelope = juce::jmax(
                1.0e-6f,
                state.analysisEnvelope[static_cast<size_t>(bin)]);

            const int envelopeLower = juce::jlimit(
                0, numberOfBins - 1, lowerBin);

            const int envelopeUpper = juce::jmin(
                numberOfBins - 1, envelopeLower + 1);

            const float destinationEnvelope =
                state.analysisEnvelope[static_cast<size_t>(envelopeLower)]
                + (state.analysisEnvelope[static_cast<size_t>(envelopeUpper)]
                   - state.analysisEnvelope[static_cast<size_t>(envelopeLower)])
                  * fraction;

            formantCompensation = juce::jlimit(
                0.5f, 2.0f,
                destinationEnvelope / sourceEnvelope);
        }

        const float compensatedMagnitude =
            magnitude * formantCompensation;

        const float sourcePower =
            compensatedMagnitude * compensatedMagnitude;

        for (int side = 0; side < 2; ++side)
        {
            const int destination = lowerBin + side;

            if (destination < 0 || destination >= numberOfBins)
                continue;

            const float weight =
                side == 0 ? 1.0f - fraction : fraction;

            if (weight <= 0.0f)
                continue;

            const size_t index =
                static_cast<size_t>(destination);

            const float weightedPower =
                sourcePower * weight;

            state.synthesisMagnitude[index] += weightedPower;

            state.synthesisFrequency[index] +=
                sourceFrequency * weightedPower;

            const float weightedMagnitude = compensatedMagnitude * weight;

            if (weightedMagnitude > state.dominantMagnitude[index])
            {
                state.dominantMagnitude[index] = weightedMagnitude;
                state.mappedPhase[index] =
                    state.analysisPhase[static_cast<size_t>(bin)];
            }
        }
    }

    for (int bin = 0; bin < numberOfBins; ++bin)
    {
        const size_t index = static_cast<size_t>(bin);

        const float accumulatedPower =
            state.synthesisMagnitude[index];

        if (accumulatedPower > 1.0e-12f)
        {
            state.synthesisFrequency[index] /=
                accumulatedPower;

            state.synthesisMagnitude[index] =
                std::sqrt(accumulatedPower);
        }
    }

    std::fill(fftData.begin(), fftData.end(), 0.0f);

    // Identify local spectral peaks.
    std::fill(state.peakForBin.begin(),
              state.peakForBin.end(), -1);

    for (int bin = 0; bin < numberOfBins; ++bin)
    {
        const float magnitude =
            state.synthesisMagnitude[static_cast<size_t>(bin)];

        const float left = bin > 0
            ? state.synthesisMagnitude[static_cast<size_t>(bin - 1)]
            : -1.0f;

        const float right = bin + 1 < numberOfBins
            ? state.synthesisMagnitude[static_cast<size_t>(bin + 1)]
            : -1.0f;

        if (magnitude > 1.0e-9f
            && magnitude >= left
            && magnitude > right)
        {
            state.peakForBin[static_cast<size_t>(bin)] = bin;
        }
    }

    // Assign every active bin to its nearest spectral peak.
    int previousPeak = -1;

    for (int bin = 0; bin < numberOfBins; ++bin)
    {
        const size_t index = static_cast<size_t>(bin);

        if (state.peakForBin[index] >= 0)
            previousPeak = bin;
        else
            state.peakForBin[index] = previousPeak;
    }

    int nextPeak = -1;

    for (int bin = numberOfBins - 1; bin >= 0; --bin)
    {
        const size_t index = static_cast<size_t>(bin);

        if (state.peakForBin[index] == bin)
            nextPeak = bin;
        else if (nextPeak >= 0)
        {
            const int previous = state.peakForBin[index];

            if (previous < 0
                || bin - nextPeak < nextPeak - previous)
            {
                state.peakForBin[index] = nextPeak;
            }
        }
    }

    // Preserve each bin's phase offset relative to its peak.
    for (int bin = 0; bin < numberOfBins; ++bin)
    {
        const size_t index = static_cast<size_t>(bin);
        const int peak = state.peakForBin[index];

        if (peak >= 0 && peak != bin)
        {
            state.mappedPhase[index] = std::remainder(
                state.mappedPhase[index]
                    - state.mappedPhase[static_cast<size_t>(peak)],
                2.0f * juce::MathConstants<float>::pi);
        }
    }

    // Advance the synthesis phase of each spectral peak.
    for (int bin = 0; bin < numberOfBins; ++bin)
    {
        const size_t index = static_cast<size_t>(bin);

        if (state.peakForBin[index] != bin)
            continue;

        const float magnitude = state.synthesisMagnitude[index];

        if (magnitude <= 1.0e-12f)
        {
            state.synthesisPhaseInitialized[index] = 0;
            state.synthesisPhase[index] = 0.0f;
            continue;
        }

        if (state.synthesisPhaseInitialized[index] == 0)
        {
            state.synthesisPhase[index] = state.mappedPhase[index];
            state.synthesisPhaseInitialized[index] = 1;
        }
        else
        {
            state.synthesisPhase[index] +=
                state.synthesisFrequency[index]
                * static_cast<float>(hopSize)
                * 2.0f * juce::MathConstants<float>::pi
                / static_cast<float>(currentSampleRate);
        }
    }

    // Lock neighbouring bins to their peak's synthesis phase.
    for (int bin = 0; bin < numberOfBins; ++bin)
    {
        const size_t index = static_cast<size_t>(bin);
        const float magnitude = state.synthesisMagnitude[index];

        if (magnitude <= 1.0e-12f)
        {
            state.synthesisPhaseInitialized[index] = 0;
            state.synthesisPhase[index] = 0.0f;
            continue;
        }

        const int peak = state.peakForBin[index];

        if (peak >= 0 && peak != bin
            && state.synthesisPhaseInitialized[
                static_cast<size_t>(peak)] != 0)
        {
            state.synthesisPhase[index] =
                state.synthesisPhase[static_cast<size_t>(peak)]
                + state.mappedPhase[index];

            // Only spectral peaks retain phase history.
            state.synthesisPhaseInitialized[index] = 0;
        }
        else if (peak != bin)
        {
            state.synthesisPhase[index] = state.mappedPhase[index];
            state.synthesisPhaseInitialized[index] = 0;
        }

        const float real =
            magnitude * std::cos(state.synthesisPhase[index]);

        const float imag =
            magnitude * std::sin(state.synthesisPhase[index]);

        fftData[static_cast<size_t>(2 * bin)] = real;

        fftData[static_cast<size_t>(2 * bin + 1)] =
            (bin == 0 || bin == fftSize / 2) ? 0.0f : imag;
    }

    fft.performRealOnlyInverseTransform(fftData.data());

    window.multiplyWithWindowingTable(fftData.data(), fftSize);

    // JUCE's inverse FFT is already normalized by 1 / fftSize.
    // With a Hann window and four-way overlap, use the
    // corresponding overlap-add compensation.
    const float normalization = 2.0f / 3.0f;

    for (int i = 0; i < fftSize; ++i)
    {
        const int outputIndex =
            (state.outputPosition + i) % fftSize;

        state.outputFifo[static_cast<size_t>(outputIndex)] +=
            fftData[static_cast<size_t>(i)]
            * normalization;
    }
}
