#pragma once

#include <juce_core/juce_core.h>
#include <array>

class PJESNoteMapper
{
public:
    struct Result
    {
        int detectedMidiNote = -1;
        int targetMidiNote = -1;
        float correctionSemitones = 0.0f;
        bool valid = false;
    };

    Result mapNote(float frequencyHz, int keyIndex, int scaleIndex) const;

private:
    static constexpr std::array<int, 12> chromatic =
    {
        0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11
    };

    static constexpr std::array<int, 7> major =
    {
        0, 2, 4, 5, 7, 9, 11
    };

    static constexpr std::array<int, 7> minor =
    {
        0, 2, 3, 5, 7, 8, 10
    };

    static constexpr std::array<int, 7> harmonicMinor =
    {
        0, 2, 3, 5, 7, 8, 11
    };

    static constexpr std::array<int, 7> melodicMinor =
    {
        0, 2, 3, 5, 7, 9, 11
    };

    static constexpr std::array<int, 5> majorPentatonic =
    {
        0, 2, 4, 7, 9
    };

    static constexpr std::array<int, 5> minorPentatonic =
    {
        0, 3, 5, 7, 10
    };
};
