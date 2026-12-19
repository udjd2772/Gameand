#include "PianoScale.h"
#include "PianoDynamics.h"
#include "PianoStringLoss.h"
#include "PianoHammerFeltCalibration.h"
#include "PianoUnisonTuning.h"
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

    const auto feltA0 = gameand::physics::PianoHammerFeltCalibration::fromMidiNote(21);
    const auto feltA3 = gameand::physics::PianoHammerFeltCalibration::fromMidiNote(57);
    const auto feltA6 = gameand::physics::PianoHammerFeltCalibration::fromMidiNote(93);
    require(std::abs(feltA0.forceScaleNewtons - 200600.0) < 1.0e-8
            && std::abs(feltA0.compressionScaleMetres - 4.9e-3) < 1.0e-12
            && std::abs(feltA0.exponent - 2.95) < 1.0e-12
            && std::abs(feltA0.hysteresisRatio - 0.947) < 1.0e-12
            && std::abs(feltA0.relaxationSeconds - 11.5e-6) < 1.0e-12
            && std::abs(feltA0.hammerRadiusMetres - 17.0e-3) < 1.0e-12,
            "A0 felt parameters must match Stulov Tables I-II medium-hammer anchor");
    require(std::abs(feltA3.forceScaleNewtons - 9430.0) < 1.0e-8
            && std::abs(feltA3.compressionScaleMetres - 1.075e-3) < 1.0e-12
            && std::abs(feltA3.exponent - 3.40) < 1.0e-12
            && std::abs(feltA3.hysteresisRatio - 0.968) < 1.0e-12
            && std::abs(feltA3.relaxationSeconds - 5.5e-6) < 1.0e-12
            && std::abs(feltA3.hammerRadiusMetres - 11.0e-3) < 1.0e-12,
            "A3 felt parameters must match Stulov Tables I-II medium-hammer anchor");
    require(std::abs(feltA6.forceScaleNewtons - 9310.0) < 1.0e-8
            && std::abs(feltA6.compressionScaleMetres - 0.875e-3) < 1.0e-12
            && std::abs(feltA6.exponent - 3.12) < 1.0e-12
            && std::abs(feltA6.hysteresisRatio - 0.985) < 1.0e-12
            && std::abs(feltA6.relaxationSeconds - 2.1e-6) < 1.0e-12
            && std::abs(feltA6.hammerRadiusMetres - 5.0e-3) < 1.0e-12,
            "A6 felt parameters must match Stulov Tables I-II medium-hammer anchor");
    double previousEpsilon = 0.0;
    double previousTau = 1.0;
    double previousHammerRadius = 1.0;
    for (int note = 21; note <= 108; ++note) {
        const auto felt = gameand::physics::PianoHammerFeltCalibration::fromMidiNote(note);
        require(std::isfinite(felt.forceScaleNewtons) && felt.forceScaleNewtons > 0.0
                && std::isfinite(felt.compressionScaleMetres) && felt.compressionScaleMetres > 0.0
                && std::isfinite(felt.exponent) && felt.exponent >= 2.0 && felt.exponent <= 4.0
                && std::isfinite(felt.hysteresisRatio) && std::isfinite(felt.relaxationSeconds)
                && std::isfinite(felt.hammerRadiusMetres)
                && felt.hammerRadiusMetres >= 5.0e-3 && felt.hammerRadiusMetres <= 17.0e-3
                && felt.hysteresisRatio >= previousEpsilon
                && felt.relaxationSeconds <= previousTau
                && felt.hysteresisRatio > 0.0 && felt.hysteresisRatio < 1.0
                && felt.relaxationSeconds > 0.0
                && felt.hammerRadiusMetres <= previousHammerRadius,
                "felt calibration must remain finite and physically bounded over all 88 keys");
        previousEpsilon = felt.hysteresisRatio;
        previousTau = felt.relaxationSeconds;
        previousHammerRadius = felt.hammerRadiusMetres;
    }

    double previousSpread = 0.0;
    for (int note = 21; note <= 108; ++note) {
        const auto spread = gameand::physics::PianoUnisonTuning::spreadCentsForNote(note);
        require(std::isfinite(spread) && spread >= previousSpread && spread >= 1.0 && spread <= 5.0,
                "unison spread must remain finite, monotonic and within literature bounds");
        previousSpread = spread;
        const auto left = gameand::physics::PianoUnisonTuning::centsForString(note, 0, 3);
        const auto centre = gameand::physics::PianoUnisonTuning::centsForString(note, 1, 3);
        const auto right = gameand::physics::PianoUnisonTuning::centsForString(note, 2, 3);
        require(std::abs(left + right) < 1.0e-12 && centre == 0.0,
                "three-string unison detuning must be symmetric around the scale pitch");
        const auto ratioProduct = gameand::physics::PianoUnisonTuning::frequencyRatio(note,0,3)
            * gameand::physics::PianoUnisonTuning::frequencyRatio(note,1,3)
            * gameand::physics::PianoUnisonTuning::frequencyRatio(note,2,3);
        require(std::abs(ratioProduct - 1.0) < 1.0e-12,
                "geometric mean of triad frequency ratios must preserve the scale fundamental");
        require(gameand::physics::PianoUnisonTuning::centsForString(note,0,1) == 0.0,
                "single bass strings must not be detuned");
    }
    require(std::abs(gameand::physics::PianoUnisonTuning::spreadCentsForNote(89)-2.0)<1.0e-12
            && std::abs(gameand::physics::PianoUnisonTuning::spreadCentsForNote(108)-5.0)<1.0e-12,
            "F6 and C8 unison spread anchors must match the published range");
    const auto twoStringSpread = gameand::physics::PianoUnisonTuning::spreadCentsForNote(60);
    require(std::abs(gameand::physics::PianoUnisonTuning::centsForString(60,0,2)
                    + 0.5*twoStringSpread)<1.0e-12
            && std::abs(gameand::physics::PianoUnisonTuning::centsForString(60,1,2)
                    - 0.5*twoStringSpread)<1.0e-12,
            "two-string courses must use symmetric half-spread tuning");

    const auto c2Loss = gameand::physics::PianoStringLoss::fromFundamentalHz(
        PianoScale::find(36)->frequencyHz);
    const auto c4Loss = gameand::physics::PianoStringLoss::fromFundamentalHz(
        PianoScale::find(60)->frequencyHz);
    const auto c7Loss = gameand::physics::PianoStringLoss::fromFundamentalHz(
        PianoScale::find(96)->frequencyHz);
    require(std::abs(c2Loss.sigma0PerSecond - 0.25) < 0.01
            && std::abs(c2Loss.sigma1MetresSquaredPerSecond - 7.5e-5) < 2.0e-6,
            "C2 frequency-dependent loss must match Bensa et al. Table I");
    require(std::abs(c4Loss.sigma0PerSecond - 1.1) < 0.02
            && std::abs(c4Loss.sigma1MetresSquaredPerSecond - 2.7e-4) < 1.0e-5,
            "C4 frequency-dependent loss must match Bensa et al. Table I");
    require(std::abs(c7Loss.sigma0PerSecond - 9.17) < 0.03
            && std::abs(c7Loss.sigma1MetresSquaredPerSecond - 2.1e-3) < 3.0e-5,
            "C7 frequency-dependent loss must match Bensa et al. Table I");
    double previousSigma0 = 0.0;
    double previousSigma1 = 0.0;
    for (const auto& entry : PianoScale::entries())
    {
        const auto loss = gameand::physics::PianoStringLoss::fromFundamentalHz(entry.frequencyHz);
        require(std::isfinite(loss.sigma0PerSecond)
                && std::isfinite(loss.sigma1MetresSquaredPerSecond)
                && loss.sigma0PerSecond >= previousSigma0
                && loss.sigma1MetresSquaredPerSecond >= previousSigma1,
                "measured string-loss calibration must be finite and nondecreasing over the piano scale");
        previousSigma0 = loss.sigma0PerSecond;
        previousSigma1 = loss.sigma1MetresSquaredPerSecond;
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
