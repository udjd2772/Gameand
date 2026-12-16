#pragma once
namespace gameand::physics {
struct PianoHammerFeltParameters {
    double forceScaleNewtons = 2.0e8;
    double compressionScaleMetres = 1.0;
    double exponent = 2.5;
    double hysteresisRatio = 0.0;
    double relaxationSeconds = 0.0;
    double hammerRadiusMetres = 0.011;
};
class PianoHammerFeltCalibration {
public:
    // Stulov (1995), medium-hammer A0/A3/A6 anchors. Compression is U/d.
    static PianoHammerFeltParameters fromMidiNote(int midiNote) noexcept;
};
} // namespace gameand::physics
