#include "PianoScale.h"
#include "PianoDynamics.h"
#include "StiffString.h"

#include <cmath>
#include <cstdlib>
#include <iostream>
#include <algorithm>

using gameand::physics::PianoScale;

namespace
{
void require(bool condition, const char* message)
{
    if (!condition)
    {
        std::cerr << "FAIL: " << message << '\n';
        std::exit(1);
    }
}
}

int main()
{
    const auto softHammer = gameand::physics::PianoDynamics::hammerVelocityFromMidiVelocity(1);
    const auto mezzoHammer = gameand::physics::PianoDynamics::hammerVelocityFromMidiVelocity(80);
    const auto forteHammer = gameand::physics::PianoDynamics::hammerVelocityFromMidiVelocity(127);
    require(gameand::physics::PianoDynamics::hammerVelocityFromMidiVelocity(0) == 0.0,
            "MIDI velocity zero must not create a hammer strike");
    require(softHammer > 0.15 && softHammer < 0.20,
            "softest MIDI velocity must map to the measured Disklavier hammer-speed range");
    require(mezzoHammer > 1.9 && mezzoHammer < 2.2,
            "MIDI 80 must map near the measured mezzo-forte hammer speed");
    require(forteHammer == 7.0,
            "hammer speed must remain inside the measured model calibration domain");
    double previousHammer = 0.0;
    for (int velocity = 1; velocity <= 127; ++velocity)
    {
        const auto hammer = gameand::physics::PianoDynamics::hammerVelocityFromMidiVelocity(velocity);
        require(std::isfinite(hammer) && hammer >= previousHammer,
                "MIDI-to-hammer velocity calibration must be finite and monotonic");
        previousHammer = hammer;
    }

    const auto& scale = PianoScale::entries();
    require(scale.size() == 88, "scale must contain all 88 piano notes");
    require(PianoScale::find(20) == nullptr, "notes below A0 must be rejected");
    require(PianoScale::find(109) == nullptr, "notes above C8 must be rejected");

    for (int midi = PianoScale::firstMidiNote; midi <= PianoScale::lastMidiNote; ++midi)
    {
        const auto* entry = PianoScale::find(midi);
        require(entry != nullptr, "every standard piano MIDI note must resolve");
        require(std::isfinite(entry->frequencyHz) && entry->frequencyHz > 0.0,
                "scale frequency must be positive");
        require(entry->speakingLengthMm > 0.0,
                "speaking length must be positive");
        require(entry->hammerDistanceMm > 0.0
                && entry->hammerDistanceMm < entry->speakingLengthMm,
                "hammer position must lie inside the speaking length");
        require(entry->tensionNewtons > 0.0,
                "per-string tension must be positive");
        require(entry->linearDensityGramsPerMetre > 0.0,
                "linear density must be positive");
        require(entry->steelCoreDiameterMm > 0.0,
                "steel core diameter must be positive");
        require(entry->stringsPerNote >= 1 && entry->stringsPerNote <= 3,
                "piano course must contain one to three strings");

        constexpr double pi = 3.14159265358979323846;
        constexpr double steelYoungsModulusPa = 2.0e11;
        const auto coreDiameter = entry->steelCoreDiameterMm * 0.001;
        const auto coreSecondMoment = pi * std::pow(coreDiameter, 4.0) / 64.0;
        gameand::physics::StiffString string;
        gameand::physics::StiffString::Parameters parameters;
        parameters.lengthMetres = entry->speakingLengthMm * 0.001;
        parameters.tensionNewtons = entry->tensionNewtons;
        parameters.linearDensityKgPerMetre = entry->linearDensityGramsPerMetre * 0.001;
        parameters.bendingStiffnessNm2 = steelYoungsModulusPa * coreSecondMoment;
        // Retain the published nominal tension as provenance, but constrain
        // the active model's effective tension to the table's declared pitch.
        const auto waveNumber = pi / parameters.lengthMetres;
        const auto rawFrequency = std::sqrt(
            (parameters.tensionNewtons * waveNumber * waveNumber
             + parameters.bendingStiffnessNm2 * waveNumber * waveNumber * waveNumber * waveNumber)
            / parameters.linearDensityKgPerMetre) / (2.0 * pi);
        const auto scaleError = std::abs(rawFrequency - entry->frequencyHz) / entry->frequencyHz;
        require(scaleError < 0.016,
                "published scale parameters must remain within their 1.6 percent pitch provenance bound");
        parameters.tensionNewtons = PianoScale::tensionForFundamental(
            *entry, parameters.bendingStiffnessNm2);
        require(parameters.tensionNewtons > 0.0
                && std::abs(parameters.tensionNewtons / entry->tensionNewtons - 1.0) < 0.03,
                "pitch-constrained tension must be positive and remain within 3 percent of the scale value");
        const auto calibratedFrequency = std::sqrt(
            (parameters.tensionNewtons * waveNumber * waveNumber
             + parameters.bendingStiffnessNm2 * waveNumber * waveNumber * waveNumber * waveNumber)
            / parameters.linearDensityKgPerMetre) / (2.0 * pi);
        require(std::abs(calibratedFrequency - entry->frequencyHz) < 1.0e-8,
                "effective tension must reproduce the declared pitch exactly in the stiff-string model");
        parameters.strikePosition = entry->hammerDistanceMm / entry->speakingLengthMm;
        require(string.prepare(48000.0, parameters),
                "every published note scale must satisfy the FDTD stability bound");
        require(string.stabilityMargin() > 0.0,
                "every note must have a positive solver stability margin");
        string.strike(2.0);
        bool contactObserved = false;
        for (int sample = 0; sample < 128; ++sample)
        {
            const auto output = string.renderOneSample();
            require(std::isfinite(output), "every note must render finite string output");
            contactObserved = contactObserved || string.lastHammerForceNewtons() > 0.0;
        }
        require(contactObserved, "every note must receive a non-zero hammer impulse");
    }

    require(PianoScale::find(21)->stringsPerNote == 1,
            "A0 must use a single bass string");
    require(PianoScale::find(31)->stringsPerNote == 2,
            "the published scale transition to two strings must be preserved");
    require(PianoScale::find(50)->stringsPerNote == 3,
            "the published scale transition to three strings must be preserved");
    require(std::abs(PianoScale::find(69)->frequencyHz - 440.0) < 1.0e-9,
            "A4 reference frequency must be 440 Hz");
    require(std::abs(PianoScale::find(108)->frequencyHz - 4186.0) < 1.0e-9,
            "C8 reference frequency must match the published scale");

    std::cout << "Published 88-note piano scale tests passed.\n";
    return 0;
}
