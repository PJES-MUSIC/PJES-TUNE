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
        state.sumPhase.assign(numberOfBins, 0.0f);
        state.analysisMagnitude.assign(numberOfBins, 0.0f);
        state.analysisFrequency.assign(numberOfBins, 0.0f);
        state.synthesisMagnitude.assign(numberOfBins, 0.0f);
        state.synthesisFrequency.assign(numberOfBins, 0.0f);
        state.overlapBuffer.assign(fftSize, 0.0f);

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
        std::fill(state.sumPhase.begin(),
                  state.sumPhase.end(), 0.0f);
        std::fill(state.overlapBuffer.begin(),
                  state.overlapBuffer.end(), 0.0f);

        state.inputPosition = 0;
        state.outputPosition = 0;
        state.samplesUntilNextHop = fftSize;
        state.phaseInitialized = false;
    }

    currentPitchRatio = 1.0f;
}

void PJESPitchShifter::process(
    juce::AudioBuffer<float>& buffer,
    float pitchShiftSemitones)
{
    if (channelStates.empty())
        return;

    if (!std::isfinite(pitchShiftSemitones))
        pitchShiftSemitones = 0.0f;

    pitchShiftSemitones =
        juce::jlimit(-12.0f, 12.0f, pitchShiftSemitones);

    const float targetRatio =
        std::pow(2.0f, pitchShiftSemitones / 12.0f);

    currentPitchRatio +=
        (targetRatio - currentPitchRatio) * 0.1f;

    const int channelsToProcess =
        juce::jmin(buffer.getNumChannels(),
                   static_cast<int>(channelStates.size()));

    for (int channel = 0; channel < channelsToProcess; ++channel)
    {
        processChannel(
            channelStates[static_cast<size_t>(channel)],
            buffer.getWritePointer(channel),
            buffer.getNumSamples(),
            currentPitchRatio);
    }
}

void PJESPitchShifter::processChannel(
    ChannelState& state,
    float* channelData,
    int numSamples,
    float pitchRatio)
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
            processFrame(state, pitchRatio);
            state.samplesUntilNextHop = hopSize;
        }
    }
}

void PJESPitchShifter::processFrame(
    ChannelState& state,
    float pitchRatio)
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
        const float real = fftData[
            static_cast<size_t>(2 * bin)];

        const float imag = fftData[
            static_cast<size_t>(2 * bin + 1)];

        const float magnitude =
            std::sqrt(real * real + imag * imag);

        const float phase = std::atan2(imag, real);

        float phaseDifference =
            phase - state.lastPhase[static_cast<size_t>(bin)];

        state.lastPhase[static_cast<size_t>(bin)] = phase;

        if (!state.phaseInitialized)
            state.sumPhase[static_cast<size_t>(bin)] = phase;

        phaseDifference -=
            static_cast<float>(bin) * expectedPhaseAdvance;

        phaseDifference = std::remainder(
            phaseDifference,
            2.0f * juce::MathConstants<float>::pi);

        const float deviation =
            phaseDifference / expectedPhaseAdvance;

        state.analysisMagnitude[static_cast<size_t>(bin)] =
            magnitude;

        state.analysisFrequency[static_cast<size_t>(bin)] =
            (static_cast<float>(bin) + deviation)
            * static_cast<float>(currentSampleRate)
            / static_cast<float>(fftSize);
    }

    state.phaseInitialized = true;

    std::fill(state.synthesisMagnitude.begin(),
              state.synthesisMagnitude.end(), 0.0f);

    std::fill(state.synthesisFrequency.begin(),
              state.synthesisFrequency.end(), 0.0f);

    for (int bin = 0; bin < numberOfBins; ++bin)
    {
        const int destination = juce::roundToInt(
            static_cast<float>(bin) * pitchRatio);

        if (destination < 0 || destination >= numberOfBins)
            continue;

        const float magnitude =
            state.analysisMagnitude[static_cast<size_t>(bin)];

        state.synthesisMagnitude[
            static_cast<size_t>(destination)] += magnitude;

        state.synthesisFrequency[
            static_cast<size_t>(destination)] +=
            state.analysisFrequency[static_cast<size_t>(bin)]
            * pitchRatio * magnitude;
    }

    for (int bin = 0; bin < numberOfBins; ++bin)
    {
        const float magnitude =
            state.synthesisMagnitude[static_cast<size_t>(bin)];

        if (magnitude > 1.0e-12f)
        {
            state.synthesisFrequency[static_cast<size_t>(bin)] /=
                magnitude;
        }
    }

    const float synthesisPhaseAdvance =
        2.0f * juce::MathConstants<float>::pi
        * static_cast<float>(hopSize)
        / static_cast<float>(fftSize);

    std::fill(fftData.begin(), fftData.end(), 0.0f);

    for (int bin = 0; bin < numberOfBins; ++bin)
    {
        const float frequency =
            state.synthesisFrequency[static_cast<size_t>(bin)];

        const float binFrequency =
            static_cast<float>(bin)
            * static_cast<float>(currentSampleRate)
            / static_cast<float>(fftSize);

        const float deviation =
            frequency - binFrequency;

        const float phaseIncrement =
            (binFrequency + deviation)
            * static_cast<float>(hopSize)
            * 2.0f * juce::MathConstants<float>::pi
            / static_cast<float>(currentSampleRate);

        state.sumPhase[static_cast<size_t>(bin)] +=
            phaseIncrement;

        const float magnitude =
            state.synthesisMagnitude[static_cast<size_t>(bin)];

        fftData[static_cast<size_t>(2 * bin)] =
            magnitude * std::cos(
                state.sumPhase[static_cast<size_t>(bin)]);

        fftData[static_cast<size_t>(2 * bin + 1)] =
            magnitude * std::sin(
                state.sumPhase[static_cast<size_t>(bin)]);
    }

    juce::ignoreUnused(synthesisPhaseAdvance);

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
