#pragma once

#include <array>

namespace gameand::physics
{
struct PianoScaleEntry
{
    double frequencyHz;
    double speakingLengthMm;
    double hammerDistanceMm;
    double tensionNewtons;
    int stringsPerNote;
    double linearDensityGramsPerMetre;
    double steelCoreDiameterMm;
};

class PianoScale
{
public:
    static constexpr int firstMidiNote = 21; // A0
    static constexpr int lastMidiNote = 108; // C8
    static constexpr std::size_t noteCount = 88;

    // Estonia-Minion grand piano scale, transcribed from the published
    // mensura table. These are design/calculated scale values, not a universal
    // Steinway/modern concert-grand scale and not per-string measured tolerances.
    static const std::array<PianoScaleEntry, noteCount>& entries() noexcept;
    static const PianoScaleEntry* find(int midiNote) noexcept;

    // Return the effective tension that makes the stiff-string continuum
    // fundamental equal the table's declared note frequency, while retaining
    // the measured/fitted scale tension as provenance in PianoScaleEntry.
    static double tensionForFundamental(const PianoScaleEntry& entry,
                                        double bendingStiffnessNm2) noexcept;
};
} // namespace gameand::physics
