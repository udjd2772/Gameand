#include "PianoScale.h"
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
        // Independently derive pitch from physical scale parameters; do not
        // use MIDI pitch to back-solve tension, length, or linear density.
        const auto waveNumber = pi / parameters.lengthMetres;
        const auto predictedFrequency = std::sqrt(
            (parameters.tensionNewtons * waveNumber * waveNumber
             + parameters.bendingStiffnessNm2 * waveNumber * waveNumber * waveNumber * waveNumber)
            / parameters.linearDensityKgPerMetre) / (2.0 * pi);
        const auto scaleError = std::abs(predictedFrequency - entry->frequencyHz) / entry->frequencyHz;
        require(scaleError < 0.016,
                "physical scale parameters must reproduce the published note frequency within 1.6 percent");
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
