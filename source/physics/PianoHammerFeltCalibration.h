#pragma once
namespace gameand::physics {
struct PianoHammerFeltParameters { double hysteresisRatio = 0.0; double relaxationSeconds = 0.0; };
class PianoHammerFeltCalibration {
public:
    // Stulov (1995), Table II, medium-hammer A0/A3/A6 anchors.
    // Only epsilon and tau are transferred; force scale/exponent need separate fitting.
    static PianoHammerFeltParameters fromMidiNote(int midiNote) noexcept;
};
} // namespace gameand::physics
