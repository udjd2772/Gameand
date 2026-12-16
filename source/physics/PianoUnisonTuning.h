#pragma once
namespace gameand::physics {
class PianoUnisonTuning {
public:
    // Literature-derived outer-string spread; a prior, not target-piano data.
    static double spreadCentsForNote(int midiNote) noexcept;
    static double centsForString(int midiNote, int stringIndex, int stringCount) noexcept;
    static double frequencyRatio(int midiNote, int stringIndex, int stringCount) noexcept;
};
} // namespace gameand::physics
