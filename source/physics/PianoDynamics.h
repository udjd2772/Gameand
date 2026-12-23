#pragma once

namespace gameand::physics
{
// Instrument-specific MIDI-to-hammer calibration derived from the measured
// Yamaha Disklavier relation reported by Goebl & Bresin (2001). The mapping is
// a provisional profile, not a MIDI standard; the 7 m/s ceiling bounds it to
// the measured piano-hammer velocity domain used by the string-model studies.
class PianoDynamics
{
public:
    static double hammerVelocityFromMidiVelocity(int midiVelocity) noexcept;
};
} // namespace gameand::physics
