#include "PianoHammerFeltCalibration.h"
#include <algorithm>
#include <cstddef>
namespace gameand::physics {
PianoHammerFeltParameters PianoHammerFeltCalibration::fromMidiNote(int midiNote) noexcept {
    struct Anchor { double note, epsilon, tau; };
    constexpr Anchor a[] = {{21.0,0.947,11.5e-6},{57.0,0.968,5.5e-6},{93.0,0.985,2.1e-6}};
    const auto note=std::clamp(static_cast<double>(midiNote),21.0,93.0);
    const std::size_t upper=note<=57.0?1:2;
    const auto& lo=a[upper-1]; const auto& hi=a[upper];
    const auto t=(note-lo.note)/(hi.note-lo.note);
    return {lo.epsilon+t*(hi.epsilon-lo.epsilon),lo.tau+t*(hi.tau-lo.tau)};
}
} // namespace gameand::physics
