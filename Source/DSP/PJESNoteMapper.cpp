#include "PJESNoteMapper.h"

#include <algorithm>
#include <cmath>

PJESNoteMapper::Result PJESNoteMapper::mapNote(
    float frequencyHz,
    int keyIndex,
    int scaleIndex) const
{
    Result result;

    if (!std::isfinite(frequencyHz) || frequencyHz <= 0.0f)
        return result;

    keyIndex = juce::jlimit(0, 11, keyIndex);
    scaleIndex = juce::jlimit(0, 6, scaleIndex);

    const float midiFloat =
        69.0f + 12.0f * std::log2(frequencyHz / 440.0f);

    if (!std::isfinite(midiFloat) || midiFloat < 0.0f || midiFloat > 127.0f)
        return result;

    const int detectedNote = juce::roundToInt(midiFloat);

    auto isAllowedPitchClass = [&](int pitchClass)
    {
        const int relativeNote = (pitchClass - keyIndex + 12) % 12;

        switch (scaleIndex)
        {
            case 0:
                return std::find(chromatic.begin(), chromatic.end(),
                                 relativeNote) != chromatic.end();

            case 1:
                return std::find(major.begin(), major.end(),
                                 relativeNote) != major.end();

            case 2:
                return std::find(minor.begin(), minor.end(),
                                 relativeNote) != minor.end();

            case 3:
                return std::find(harmonicMinor.begin(), harmonicMinor.end(),
                                 relativeNote) != harmonicMinor.end();

            case 4:
                return std::find(melodicMinor.begin(), melodicMinor.end(),
                                 relativeNote) != melodicMinor.end();

            case 5:
                return std::find(majorPentatonic.begin(), majorPentatonic.end(),
                                 relativeNote) != majorPentatonic.end();

            case 6:
                return std::find(minorPentatonic.begin(), minorPentatonic.end(),
                                 relativeNote) != minorPentatonic.end();

            default:
                return false;
        }
    };

    int bestTarget = -1;
    float smallestDistance = 1000.0f;

    for (int candidate = detectedNote - 12;
         candidate <= detectedNote + 12;
         ++candidate)
    {
        if (candidate < 0 || candidate > 127)
            continue;

        const int pitchClass = candidate % 12;

        if (!isAllowedPitchClass(pitchClass))
            continue;

        const float distance =
            std::abs(midiFloat - static_cast<float>(candidate));

        if (distance < smallestDistance)
        {
            smallestDistance = distance;
            bestTarget = candidate;
        }
    }

    if (bestTarget < 0)
        return result;

    result.detectedMidiNote = detectedNote;
    result.targetMidiNote = bestTarget;
    result.correctionSemitones =
        static_cast<float>(bestTarget) - midiFloat;
    result.valid = true;

    return result;
}
