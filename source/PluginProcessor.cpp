#include "PluginProcessor.h"
#include "PluginEditor.h"
#include "physics/PianoScale.h"
#include "physics/PianoDynamics.h"
#include "physics/PianoStringLoss.h"
#include "physics/PianoHammerFeltCalibration.h"
#include "physics/PianoUnisonTuning.h"

#include <algorithm>
#include <cmath>
#include <complex>
#include <limits>

namespace
{
double soundboardContactStiffnessAtKeyPosition(
    const gameand::physics::Soundboard& board,
    double keyPosition, double frequencyHz, double sampleRate,
    double contactStiffness) noexcept
{
    constexpr double pi = 3.1415926535897932384626433832795;
    constexpr std::size_t bridgeZoneCount =
        gameand::physics::Soundboard::bridgeZoneCount;
    if (!std::isfinite(keyPosition) || !std::isfinite(frequencyHz)
        || !std::isfinite(sampleRate) || !std::isfinite(contactStiffness)
        || frequencyHz <= 0.0 || sampleRate <= 0.0 || contactStiffness <= 0.0)
        return 0.0;

    // Match the production eight-port interpolation exactly. The course uses
    // the linearly interpolated port displacement, so interpolate each modal
    // residue before forming its point-force/point-displacement transfer.
    const auto key = std::clamp(keyPosition, 0.0, 1.0);
    const auto coordinate = std::clamp(
        key * static_cast<double>(bridgeZoneCount) - 0.5,
        0.0, static_cast<double>(bridgeZoneCount - 1));
    const auto low = static_cast<std::size_t>(std::floor(coordinate));
    const auto high = std::min(low + 1, bridgeZoneCount - 1);
    const auto fraction = coordinate - static_cast<double>(low);
    const auto zoneX = [](std::size_t zone)
    {
        return 0.10 + 0.80 * (static_cast<double>(zone) + 0.5) / 8.0;
    };

    // The production board is a sampled second-order recurrence:
    // q[n+1] = a*q[n] - r^2*q[n-1] + b*F[n].
    // Courses consume the next-sample midpoint displacement
    // (q[n] + q[n+1])/2. Use that exact discrete transfer instead of the
    // continuous-time mobility, which is not the runtime interface map.
    const auto phase = 2.0 * pi * frequencyHz / sampleRate;
    const auto z = std::polar(1.0, phase);
    const auto midpointWeight = 0.5 * (std::complex<double>(1.0, 0.0) + z);
    std::complex<double> boardCompliance {};
    for (std::size_t mode = 0; mode < board.activeModeCount(); ++mode)
    {
        const auto frequency = board.modalFrequency(mode);
        if (!std::isfinite(frequency) || frequency <= 0.0)
            continue;
        const auto shapeLow = board.modeShapeAt(mode, zoneX(low), 0.12);
        const auto shapeHigh = board.modeShapeAt(mode, zoneX(high), 0.12);
        const auto shape = shapeLow * (1.0 - fraction) + shapeHigh * fraction;
        const auto omega = 2.0 * pi * frequency;
        const auto sigma = 0.5 * board.modalLossFactor(mode) * omega;
        const auto dampedSquared = omega * omega - sigma * sigma;
        if (!(dampedSquared > 0.0) || !std::isfinite(dampedSquared))
            continue;
        const auto damped = std::sqrt(dampedSquared);
        const auto dt = 1.0 / sampleRate;
        const auto decay = std::exp(-sigma * dt);
        const auto angle = damped * dt;
        const auto cosine = std::cos(angle);
        const auto sineOverDamped = std::sin(angle) / damped;
        const auto phi11 = decay * (cosine + sigma * sineOverDamped);
        const auto phi12 = decay * sineOverDamped;
        const auto phi22 = decay * (cosine - sigma * sineOverDamped);
        const auto forceToPosition = (1.0 - phi11) / (omega * omega);
        const auto forceToVelocity = phi12;
        const auto previousForceScale = phi12 * forceToVelocity
            - phi22 * forceToPosition;
        const auto recurrence = phi11 + phi22;
        const auto determinant = decay * decay;
        const auto denominator = z - recurrence + determinant / z;
        const auto numerator = forceToPosition + previousForceScale / z;
        if (!(std::norm(denominator) > 0.0)
            || !std::isfinite(forceToPosition)
            || !std::isfinite(previousForceScale))
            continue;
        const auto modalTransfer = midpointWeight * numerator / denominator;
        boardCompliance += (shape * shape) * modalTransfer;
    }

    // Exact rank-one spring condensation using the same discrete midpoint
    // compliance used by the live course/board interface.
    const auto denominator = std::complex<double>(1.0, 0.0)
        + contactStiffness * boardCompliance;
    if (!(std::norm(denominator) > 0.0))
        return 0.0;
    const auto effectiveStiffness = contactStiffness / denominator;
    return std::isfinite(effectiveStiffness.real())
        ? effectiveStiffness.real() : 0.0;
}

double coupledCourseTension(const gameand::physics::PianoScaleEntry& scale,
                            double bendingStiffness, double sampleRate,
                            std::size_t stringCount, double bridgeMass,
                            double bridgeAngularFrequency,
                            double soundboardContactStiffness) noexcept
{
    using gameand::physics::PianoScale;
    constexpr double pi = 3.1415926535897932384626433832795;
    const auto isolatedTension = PianoScale::tensionForFundamental(scale, bendingStiffness);
    if (!(isolatedTension > 0.0) || stringCount == 0 || stringCount > 3)
        return isolatedTension;

    const auto length = scale.speakingLengthMm * 0.001;
    const auto density = scale.linearDensityGramsPerMetre * 0.001;
    const auto stringMass = density * length;
    const auto targetOmega = 2.0 * pi * scale.frequencyHz;
    const auto targetOmegaSquared = targetOmega * targetOmega;
    const auto bridgeEffectiveMass = bridgeMass
        + static_cast<double>(stringCount) * stringMass / 3.0;

    // The bridge coordinate is shared by every string in a course. Its
    // off-diagonal mass terms shift the collective speaking mode above the
    // isolated fixed-end string frequency. Solve the scalar Schur-complement
    // eigencondition so the coupled course, not an uncoupled string, lands on
    // the published key frequency.
    const auto eigenResidual = [&](double tension)
    {
        // The moving bridge is attached to the real 48-mode plate through
        // the production contact spring. Condense the plate modal coordinates
        // at the target frequency so tension is tuned for the complete
        // string-course/bridge/contact/soundboard mode, not an isolated bridge.
        const auto bridgeStiffness = static_cast<double>(stringCount) * tension / length
            + bridgeMass * bridgeAngularFrequency * bridgeAngularFrequency
            + soundboardContactStiffness;
        double modalCompliance = 0.0;
        for (std::size_t n = 1; n <= 32; ++n)
        {
            const auto waveNumber = static_cast<double>(n) * pi / length;
            const auto omegaSquared = (tension / density) * waveNumber * waveNumber
                + (bendingStiffness / density) * waveNumber * waveNumber
                    * waveNumber * waveNumber;
            if (std::sqrt(omegaSquared) / (2.0 * pi) >= sampleRate * 0.30)
                break;
            const auto modalMass = 0.5 * stringMass;
            const auto coupling = stringMass * ((n % 2 == 1) ? 1.0 : -1.0)
                / (static_cast<double>(n) * pi);
            const auto denominator = modalMass * (omegaSquared - targetOmegaSquared);
            if (std::abs(denominator) < 1.0e-18)
                return std::copysign(1.0e30, -denominator);
            modalCompliance += static_cast<double>(stringCount)
                * coupling * coupling / denominator;
        }
        return bridgeStiffness - targetOmegaSquared * bridgeEffectiveMass
            - targetOmegaSquared * targetOmegaSquared * modalCompliance;
    };

    auto low = isolatedTension * 0.5;
    auto high = isolatedTension * (1.0 - 1.0e-8);
    auto lowResidual = eigenResidual(low);
    const auto highResidual = eigenResidual(high);
    for (int expand = 0; expand < 12 && lowResidual >= 0.0; ++expand)
    {
        low *= 0.5;
        lowResidual = eigenResidual(low);
    }
    if (!std::isfinite(lowResidual) || !std::isfinite(highResidual)
        || lowResidual >= 0.0 || highResidual <= 0.0)
        return isolatedTension;

    for (int iteration = 0; iteration < 56; ++iteration)
    {
        const auto middle = 0.5 * (low + high);
        if (eigenResidual(middle) > 0.0)
            high = middle;
        else
            low = middle;
    }
    return 0.5 * (low + high);
}
}

GameandAudioProcessor::GameandAudioProcessor()
    : AudioProcessor(BusesProperties()
        .withOutput("Output", juce::AudioChannelSet::stereo(), true))
{
}

void GameandAudioProcessor::prepareToPlay(double sampleRate, int)
{
    currentSampleRate = sampleRate;
    // The Schur-complement tension solve uses a bounded bisection with repeated
    // modal-compliance evaluation. Cache all 88 key solutions during preparation
    // so a MIDI note-on cannot trigger that work on the audio thread.
    constexpr double pi = 3.1415926535897932384626433832795;
    constexpr double steelYoungsModulusPa = 2.0e11;
    constexpr double bridgeMassKg = 0.12;
    constexpr double bridgeContactStiffnessNPerM = 4.8e5;
    constexpr double bridgeContactDampingNsPerM = 2.5;
    // The note tension solve needs the same prepared plate modes used by the
    // real-time soundboard. Prepare the plate before deriving any key strings.
    if (!soundboard.prepare(sampleRate))
        return;
    soundboard.reset();
    preparedCourses = std::make_unique<
        std::array<gameand::physics::CoupledPianoCourse, 88>>();
    for (int note = 21; note <= 108; ++note)
    {
        const auto keyIndex = static_cast<std::size_t>(note - 21);
        const auto* scale = gameand::physics::PianoScale::find(note);
        if (scale == nullptr)
        {
            preparedKeyTensions[keyIndex] = 0.0;
            continue;
        }
        const auto coreDiameterMetres = scale->steelCoreDiameterMm * 0.001;
        const auto coreSecondMoment = pi * std::pow(coreDiameterMetres, 4.0) / 64.0;
        const auto bendingStiffness = steelYoungsModulusPa * coreSecondMoment;
        const auto bridgeAngularFrequency = 2.0 * pi
            * (125.0 + 1.35 * static_cast<double>(note));
        const auto stringCount = static_cast<std::size_t>(scale->stringsPerNote);
        const auto keyPosition = static_cast<double>(note - 21) / 87.0;
        const auto soundboardContactStiffness =
            soundboardContactStiffnessAtKeyPosition(soundboard, keyPosition,
                scale->frequencyHz, sampleRate, bridgeContactStiffnessNPerM);
        const auto tension = coupledCourseTension(*scale, bendingStiffness,
            sampleRate, stringCount, bridgeMassKg, bridgeAngularFrequency,
            soundboardContactStiffness);
        preparedKeyTensions[keyIndex] = tension;
        if (!std::isfinite(tension) || tension <= 0.0)
            continue;

        gameand::physics::CoupledPianoCourse::Parameters p;
        p.sampleRate = sampleRate;
        p.stringCount = stringCount;
        p.hammerMassKg = 0.008;
        p.hammerGapMetres = 0.002;
        const auto felt = gameand::physics::PianoHammerFeltCalibration::fromMidiNote(note);
        p.feltForceScaleNewtons = felt.forceScaleNewtons;
        p.feltCompressionScaleMetres = felt.compressionScaleMetres;
        p.feltExponent = felt.exponent;
        p.feltRelaxationSeconds = felt.relaxationSeconds;
        p.feltHysteresisRatio = felt.hysteresisRatio;
        p.damperFallTimeSeconds = 0.015;
        p.bridgeMassKg = bridgeMassKg;
        p.bridgeAngularFrequency = bridgeAngularFrequency;
        p.bridgeLossPerSecond = 0.65;
        p.bridgeContactStiffnessNPerM = bridgeContactStiffnessNPerM;
        p.bridgeContactDampingNsPerM = bridgeContactDampingNsPerM;
        const auto stringLoss = gameand::physics::PianoStringLoss::fromFundamentalHz(
            scale->frequencyHz);
        for (std::size_t i = 0; i < stringCount; ++i)
        {
            auto& string = p.strings[i];
            string.lengthMetres = scale->speakingLengthMm * 0.001;
            string.tensionNewtons = tension;
            string.linearDensityKgPerMetre = scale->linearDensityGramsPerMetre * 0.001;
            string.bendingStiffnessNm2 = bendingStiffness;
            string.sigma0PerSecond = stringLoss.sigma0PerSecond;
            string.sigma1MetresSquaredPerSecond = stringLoss.sigma1MetresSquaredPerSecond;
            string.strikePosition = scale->hammerDistanceMm / scale->speakingLengthMm;
            string.hammerRadiusMetres = felt.hammerRadiusMetres;
            string.damperPosition = 0.14;
            string.damperWidthMetres = 0.02;
            // The Estonia-Minion scale has no damper above D6 in this
            // provisional grand-piano profile; upper strings ring freely.
            string.damperStrength = note <= 86 ? 0.1 : 0.0;
            string.detuningRatio = gameand::physics::PianoUnisonTuning::frequencyRatio(
                note, static_cast<int>(i), static_cast<int>(stringCount));
        }
        if (!(*preparedCourses)[keyIndex].prepare(p))
            preparedKeyTensions[keyIndex] = 0.0;
    }
    previousBridgePortForceGuess.fill(0.0);
    bridgePortInverseResidualJacobianValid = false;
    bridgePortSolveConverged = true;
    bridgePortSolveIterations = 0;
    bridgePortSolveResidualNewtons = 0.0;
    blockBridgePortSolveFailureSamples = 0;
    blockMaximumBridgePortSolveIterations = 0;
    blockMaximumBridgePortWorkResidualJoules = 0.0;
    blockMaximumBridgePortWorkRelativeResidual = 0.0;
    totalBridgePortSolveIterationsSincePrepare = 0;
    bridgePortSolveSampleCountSincePrepare = 0;
    maximumBridgePortSolveIterationsSincePrepare = 0;
    bridgePortSolveFailureSampleCountSincePrepare = 0;
    maximumBridgePortWorkResidualJoulesSincePrepare = 0.0;
    maximumBridgePortWorkRelativeResidualSincePrepare = 0.0;
    courseBridgeVelocityCaptureCount = 0;
    voiceAge = 0;
    activeVoiceCount = 0;
    sustainPedalAmount = 0.0;
    for (auto& voice : voices)
    {
        voice.active = false;
        voice.course.reset();
        voice.note = -1;
        voice.samplesUntilRetire = 0;
        voice.age = 0;
        voice.keyDown = false;
    }
}

void GameandAudioProcessor::releaseResources()
{
    soundboard.reset();
    activeVoiceCount = 0;
    previousBridgePortForceGuess.fill(0.0);
    bridgePortInverseResidualJacobianValid = false;
    bridgePortSolveConverged = true;
    bridgePortSolveIterations = 0;
    bridgePortSolveResidualNewtons = 0.0;
    blockBridgePortSolveFailureSamples = 0;
    blockMaximumBridgePortSolveIterations = 0;
    blockMaximumBridgePortWorkResidualJoules = 0.0;
    blockMaximumBridgePortWorkRelativeResidual = 0.0;
    courseBridgeVelocityCaptureCount = 0;
    for (auto& voice : voices)
    {
        voice.active = false;
        voice.course.reset();
    }
}

bool GameandAudioProcessor::isBusesLayoutSupported(const BusesLayout& layouts) const
{
    const auto output = layouts.getMainOutputChannelSet();
    return output == juce::AudioChannelSet::mono() || output == juce::AudioChannelSet::stereo();
}

void GameandAudioProcessor::setPolyphony(std::size_t requestedVoices) noexcept
{
    if (std::find(polyphonyChoices.begin(), polyphonyChoices.end(), requestedVoices)
        != polyphonyChoices.end())
        configuredPolyphony.store(requestedVoices, std::memory_order_relaxed);
}

void GameandAudioProcessor::noteOn(int note, float velocity) noexcept
{
    if (velocity <= 0.0f || !std::isfinite(velocity))
        return;

    if (note < 21 || note > 108)
        return;
    const auto keyIndex = static_cast<std::size_t>(note - 21);
    if (preparedCourses == nullptr || !std::isfinite(preparedKeyTensions[keyIndex])
        || preparedKeyTensions[keyIndex] <= 0.0)
        return;

    // Read the user-selected ceiling once per note event. No automatic
    // workload reduction is applied; this scan is bounded by that selection.
    const auto voiceLimit = std::min(configuredPolyphony.load(std::memory_order_relaxed),
                                     maximumPolyphony);
    Voice* selected = nullptr;
    for (std::size_t i = 0; i < voiceLimit; ++i)
    {
        if (!voices[i].active)
        {
            selected = &voices[i];
            break;
        }
    }
    if (selected == nullptr)
    {
        selected = &*std::min_element(voices.begin(), voices.begin()
            + static_cast<std::ptrdiff_t>(voiceLimit),
            [](const Voice& a, const Voice& b) { return a.age < b.age; });
    }

    const auto selectedIndex = static_cast<std::size_t>(selected - voices.data());
    const auto wasAlreadyActive = selected->active;
    // Note admission, retrigger and voice stealing change the course set.
    bridgePortInverseResidualJacobianValid = false;
    selected->active = false;
    selected->keyDown = false;
    selected->note = -1;
    selected->samplesUntilRetire = 0;
    // Copy the fully validated, sample-rate-specific course state prepared
    // off the audio thread. No modal setup or parameter solve occurs on note-on.
    selected->course = (*preparedCourses)[keyIndex];
    selected->course.strike(gameand::physics::PianoDynamics::hammerVelocityFromMidiVelocity(
        static_cast<int>(std::lround(static_cast<double>(velocity) * 127.0))));
    // Initialize immutable trial coefficients once per voice assignment.
    couplingTrialCourses[selectedIndex] = selected->course;
    selected->note = note;
    selected->samplesUntilRetire = 0;
    selected->age = ++voiceAge;
    selected->active = true;
    selected->keyDown = true;
    if (!wasAlreadyActive && activeVoiceCount < activeVoiceIndices.size())
        activeVoiceIndices[activeVoiceCount++] = selectedIndex;
}

void GameandAudioProcessor::noteOff(int note) noexcept
{
    for (auto& voice : voices)
    {
        if (voice.active && voice.keyDown && voice.note == note)
        {
            bridgePortInverseResidualJacobianValid = false;
            voice.keyDown = false;
            voice.course.release();
            voice.course.setDamperContactTarget(1.0 - sustainPedalAmount);
            // A fully depressed sustain pedal keeps the released course alive.
            if (voice.samplesUntilRetire == 0 && sustainPedalAmount < 1.0)
                voice.samplesUntilRetire = static_cast<int>(currentSampleRate * 5.0);
        }
    }
}

double GameandAudioProcessor::renderVoiceMix() noexcept
{
    using Soundboard = gameand::physics::Soundboard;
    constexpr int maximumPortSolveIterations = 32;
    constexpr double portSolveRelativeTolerance = 1.0e-13;

    auto forceGuess = previousBridgePortForceGuess;
    Soundboard::BridgeZoneForces measuredForces {};
    bridgePortSolveConverged = activeVoiceCount == 0;
    bridgePortSolveIterations = 0;
    bridgePortSolveResidualNewtons = 0.0;

    // Solve the exact affine board port before advancing either subsystem.
    // Every trial starts from the same pre-sample course state: iterations are
    // algebraic replays and do not advance physical time. A depth-one Anderson
    // secant step accelerates the eight-zone fixed point without changing its
    // solution; a bounded safeguard falls back to the ordinary Picard update.
    using PortVector = std::array<double, Soundboard::bridgeZoneCount>;
    using PortMatrix = std::array<PortVector, Soundboard::bridgeZoneCount>;
    PortVector previousForceInput {};
    PortVector previousResidual {};
    PortMatrix inverseResidualJacobian {};
    if (bridgePortInverseResidualJacobianValid)
        inverseResidualJacobian = inverseBridgePortResidualJacobian;
    else
        for (std::size_t zone = 0; zone < Soundboard::bridgeZoneCount; ++zone)
            inverseResidualJacobian[zone][zone] = -1.0;
    bool havePreviousResidual = false;
    for (int iteration = 0;
         iteration < maximumPortSolveIterations && activeVoiceCount > 0;
         ++iteration)
    {
        const auto inputForces = forceGuess;
        // All notes share this force vector and the same eight-zone affine
        // board response. Evaluate the port rows once per solve iteration.
        const auto portStates = soundboard.nextSampleBridgePortStates(inputForces);
        measuredForces.fill(0.0);
        for (std::size_t activeIndex = 0; activeIndex < activeVoiceCount; ++activeIndex)
        {
            const auto voiceIndex = activeVoiceIndices[activeIndex];
            const auto& voice = voices[voiceIndex];
            const auto keyPosition = static_cast<double>(voice.note - 21) / 87.0;
            auto& trial = couplingTrialCourses[voiceIndex];
            if (!trial.copyDynamicStateFrom(voice.course))
                trial = voice.course; // Safe fallback for an uninitialized workspace.
            const auto portState = soundboard.nextSamplePortStateAt(
                keyPosition, portStates);
            trial.setExternalBoardPortState(portState.midpointDisplacementMetres,
                portState.discreteVelocityMetresPerSecond);
            (void) trial.renderOneSample();
            Soundboard::distributeBridgeForce(measuredForces,
                trial.bridgeContactForceSampleAverageNewtons(), keyPosition);
        }

        std::array<double, Soundboard::bridgeZoneCount> residualVector {};
        double residual = 0.0;
        double forceScale = 1.0;
        for (std::size_t zone = 0; zone < Soundboard::bridgeZoneCount; ++zone)
        {
            residualVector[zone] = measuredForces[zone] - inputForces[zone];
            residual = std::max(residual, std::abs(residualVector[zone]));
            forceScale = std::max(forceScale, std::abs(measuredForces[zone]));
        }
        bridgePortSolveIterations = iteration + 1;
        bridgePortSolveResidualNewtons = residual;
        if (residual <= portSolveRelativeTolerance * forceScale)
        {
            bridgePortSolveConverged = true;
            break;
        }

        auto nextForceGuess = measuredForces;
        bool usedBroydenStep = false;
        if (havePreviousResidual)
        {
            PortVector step {};
            PortVector residualChange {};
            PortVector inverseProduct {};
            PortVector inverseRowProduct {};
            double denominator = 0.0;
            double stepNormSquared = 0.0;
            double inverseProductNormSquared = 0.0;
            for (std::size_t zone = 0; zone < Soundboard::bridgeZoneCount; ++zone)
            {
                step[zone] = inputForces[zone] - previousForceInput[zone];
                residualChange[zone] = residualVector[zone] - previousResidual[zone];
                stepNormSquared += step[zone] * step[zone];
            }

            // Good inverse-Broyden update for R(F)=G(F)-F:
            // B_{k+1}=B_k+(s-B_k*y)(s^T*B_k)/(s^T*B_k*y).
            // B starts at -I, which is the exact inverse for an uncoupled
            // residual R(F)=-F+constant. This captures cross-port derivatives
            // without extra course replays or finite-difference evaluations.
            for (std::size_t row = 0; row < Soundboard::bridgeZoneCount; ++row)
            {
                for (std::size_t column = 0; column < Soundboard::bridgeZoneCount; ++column)
                    inverseProduct[row] += inverseResidualJacobian[row][column]
                        * residualChange[column];
                inverseProductNormSquared += inverseProduct[row] * inverseProduct[row];
                denominator += step[row] * inverseProduct[row];
            }
            for (std::size_t column = 0; column < Soundboard::bridgeZoneCount; ++column)
                for (std::size_t row = 0; row < Soundboard::bridgeZoneCount; ++row)
                    inverseRowProduct[column] += step[row]
                        * inverseResidualJacobian[row][column];

            const auto denominatorScale = std::sqrt(
                stepNormSquared * inverseProductNormSquared);
            const auto denominatorFloor = 64.0
                * std::numeric_limits<double>::epsilon()
                * std::max(denominatorScale, std::numeric_limits<double>::min());
            if (std::isfinite(denominator)
                && std::abs(denominator) > denominatorFloor)
            {
                bool finiteInverse = true;
                for (std::size_t row = 0; row < Soundboard::bridgeZoneCount; ++row)
                    for (std::size_t column = 0; column < Soundboard::bridgeZoneCount; ++column)
                    {
                        const auto correction = (step[row] - inverseProduct[row])
                            * inverseRowProduct[column] / denominator;
                        inverseResidualJacobian[row][column] += correction;
                        finiteInverse = finiteInverse
                            && std::isfinite(inverseResidualJacobian[row][column]);
                    }
                if (!finiteInverse)
                {
                    inverseResidualJacobian = {};
                    for (std::size_t zone = 0; zone < Soundboard::bridgeZoneCount; ++zone)
                        inverseResidualJacobian[zone][zone] = -1.0;
                }
            }

            // Apply the full inverse-Jacobian step. Keep the existing local
            // trust-region bound and fall back to the prior scalar Anderson
            // acceleration, then to the ordinary Picard update, if rejected.
            PortVector candidate = inputForces;
            double maximumCorrection = 0.0;
            bool finiteCandidate = true;
            for (std::size_t row = 0; row < Soundboard::bridgeZoneCount; ++row)
            {
                double inverseResidual = 0.0;
                for (std::size_t column = 0; column < Soundboard::bridgeZoneCount; ++column)
                    inverseResidual += inverseResidualJacobian[row][column]
                        * residualVector[column];
                const auto correction = -inverseResidual;
                candidate[row] += correction;
                maximumCorrection = std::max(maximumCorrection, std::abs(correction));
                finiteCandidate = finiteCandidate && std::isfinite(candidate[row]);
            }
            if (finiteCandidate && maximumCorrection <= 2.0 * residual)
            {
                nextForceGuess = candidate;
                usedBroydenStep = true;
            }
        }

        if (havePreviousResidual && !usedBroydenStep)
        {
            double residualDotDifference = 0.0;
            double residualDifferenceSquared = 0.0;
            for (std::size_t zone = 0; zone < Soundboard::bridgeZoneCount; ++zone)
            {
                const auto residualDifference =
                    residualVector[zone] - previousResidual[zone];
                residualDotDifference += residualVector[zone] * residualDifference;
                residualDifferenceSquared += residualDifference * residualDifference;
            }

            if (residualDifferenceSquared > 1.0e-30)
            {
                const auto gamma = residualDotDifference / residualDifferenceSquared;
                if (std::isfinite(gamma) && std::abs(gamma) <= 2.0)
                {
                    auto candidate = measuredForces;
                    double maximumCorrection = 0.0;
                    bool finiteCandidate = true;
                    for (std::size_t zone = 0; zone < Soundboard::bridgeZoneCount; ++zone)
                    {
                        const auto inputDifference =
                            inputForces[zone] - previousForceInput[zone];
                        const auto residualDifference =
                            residualVector[zone] - previousResidual[zone];
                        const auto correction = gamma
                            * (inputDifference + residualDifference);
                        candidate[zone] -= correction;
                        maximumCorrection = std::max(maximumCorrection,
                            std::abs(correction));
                        finiteCandidate = finiteCandidate
                            && std::isfinite(candidate[zone]);
                    }
                    if (finiteCandidate && maximumCorrection <= 2.0 * residual)
                        nextForceGuess = candidate;
                }
            }
        }

        previousForceInput = inputForces;
        previousResidual = residualVector;
        havePreviousResidual = true;
        forceGuess = nextForceGuess;
    }
    // Reuse the converged inverse-Jacobian approximation on the next sample
    // of the same active course/contact set. A failed solve is never retained.
    if (activeVoiceCount > 0 && bridgePortSolveConverged)
    {
        inverseBridgePortResidualJacobian = inverseResidualJacobian;
        bridgePortInverseResidualJacobianValid = true;
    }
    else
    {
        bridgePortInverseResidualJacobianValid = false;
    }

    blockMaximumBridgePortSolveIterations = std::max(
        blockMaximumBridgePortSolveIterations, bridgePortSolveIterations);
    if (activeVoiceCount > 0 && bridgePortSolveIterations > 0)
    {
        totalBridgePortSolveIterationsSincePrepare +=
            static_cast<std::uint64_t>(bridgePortSolveIterations);
        ++bridgePortSolveSampleCountSincePrepare;
        maximumBridgePortSolveIterationsSincePrepare = std::max(
            maximumBridgePortSolveIterationsSincePrepare, bridgePortSolveIterations);
    }
    if (!bridgePortSolveConverged)
    {
        ++blockBridgePortSolveFailureSamples;
        ++bridgePortSolveFailureSampleCountSincePrepare;
    }

    // Commit the last replayed course states exactly once. Their reactions
    // form the board load vector used by the same affine solve.
    double courseBoardPortWorkJoules = 0.0;
    std::size_t activeIndex = 0;
    while (activeIndex < activeVoiceCount)
    {
        const auto voiceIndex = activeVoiceIndices[activeIndex];
        auto& voice = voices[voiceIndex];
        if (!voice.course.copyDynamicStateFrom(couplingTrialCourses[voiceIndex]))
            voice.course = couplingTrialCourses[voiceIndex]; // Safe compatibility fallback.
        courseBoardPortWorkJoules +=
            voice.course.bridgeContactBoardPortWorkJoules();
        if (courseBridgeVelocityCaptureEnabled && voice.note == 69
            && courseBridgeVelocityCaptureCount < courseBridgeVelocityCaptureCapacity)
        {
            courseBridgeVelocityCapture[courseBridgeVelocityCaptureCount++] =
                voice.course.bridgeVelocityMetresPerSecond();
        }

        if (voice.samplesUntilRetire > 0)
        {
            --voice.samplesUntilRetire;
            if (voice.samplesUntilRetire == 0)
            {
                bridgePortInverseResidualJacobianValid = false;
                voice.active = false;
                voice.note = -1;
                activeVoiceIndices[activeIndex] = activeVoiceIndices[activeVoiceCount - 1];
                --activeVoiceCount;
                continue;
            }
        }
        ++activeIndex;
    }

    for (std::size_t zone = 0; zone < Soundboard::bridgeZoneCount; ++zone)
    {
        const auto keyPosition = (static_cast<double>(zone) + 0.5)
            / static_cast<double>(Soundboard::bridgeZoneCount);
        soundboard.addBridgeForce(measuredForces[zone], keyPosition);
    }
    double boardDiscretePortWorkJoules = 0.0;
    for (std::size_t zone = 0; zone < Soundboard::bridgeZoneCount; ++zone)
    {
        const auto keyPosition = (static_cast<double>(zone) + 0.5)
            / static_cast<double>(Soundboard::bridgeZoneCount);
        const auto discreteVelocity =
            soundboard.nextSampleDiscreteVelocityAt(keyPosition, measuredForces);
        boardDiscretePortWorkJoules += measuredForces[zone]
            * discreteVelocity / currentSampleRate;
    }
    const auto portWorkResidual = std::abs(
        courseBoardPortWorkJoules - boardDiscretePortWorkJoules);
    const auto portWorkScale = std::max(
        std::max(std::abs(courseBoardPortWorkJoules),
                 std::abs(boardDiscretePortWorkJoules)), 1.0e-18);
    blockMaximumBridgePortWorkResidualJoules = std::max(
        blockMaximumBridgePortWorkResidualJoules, portWorkResidual);
    blockMaximumBridgePortWorkRelativeResidual = std::max(
        blockMaximumBridgePortWorkRelativeResidual, portWorkResidual / portWorkScale);
    maximumBridgePortWorkResidualJoulesSincePrepare = std::max(
        maximumBridgePortWorkResidualJoulesSincePrepare, portWorkResidual);
    maximumBridgePortWorkRelativeResidualSincePrepare = std::max(
        maximumBridgePortWorkRelativeResidualSincePrepare,
        portWorkResidual / portWorkScale);

    previousBridgePortForceGuess = measuredForces;

    // One soundboard recurrence follows the simultaneous course solve.
    return soundboard.render();
}

template <typename Sample>
void GameandAudioProcessor::processBlockImpl(juce::AudioBuffer<Sample>& buffer, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals noDenormals;
    buffer.clear();
    const auto numSamples = buffer.getNumSamples();
    const auto numChannels = buffer.getNumChannels();
    if (numSamples <= 0 || numChannels <= 0)
    {
        midi.clear();
        return;
    }

    blockBridgePortSolveFailureSamples = 0;
    blockMaximumBridgePortSolveIterations = 0;
    blockMaximumBridgePortWorkResidualJoules = 0.0;
    blockMaximumBridgePortWorkRelativeResidual = 0.0;

    std::array<Sample*, 2> output {};
    for (int channel = 0; channel < std::min(numChannels, 2); ++channel)
        output[static_cast<std::size_t>(channel)] = buffer.getWritePointer(channel);

    // Soundboard::render() returns acoustic pressure in pascals. Align
    // 1 Pa (approximately 94 dB SPL) to -18 dBFS, a conservative studio
    // reference level that preserves headroom for coherent multi-note sums.
    // This is a unit conversion/calibration, not a limiter or per-chord
    // normalizer; the physical pressure sum remains linear and unclipped.
    constexpr double pascalsToFullScale = 0.12589254117941673; // -18 dBFS / Pa
    auto renderRange = [&](int begin, int end)
    {
        for (int sample = begin; sample < end; ++sample)
        {
            const auto pressurePascals = renderVoiceMix();
            const auto value = static_cast<Sample>(
                pressurePascals * pascalsToFullScale);
            for (int channel = 0; channel < std::min(numChannels, 2); ++channel)
                output[static_cast<std::size_t>(channel)][sample] = value;
        }
    };

    int cursor = 0;
    for (const auto metadata : midi)
    {
        const auto eventSample = std::clamp(metadata.samplePosition, cursor, numSamples);
        renderRange(cursor, eventSample);
        const auto message = metadata.getMessage();
        if (message.isNoteOff())
            noteOff(message.getNoteNumber());
        else if (message.isNoteOn())
            noteOn(message.getNoteNumber(), message.getFloatVelocity());
        else if (message.isController()
            && message.getControllerNumber() == 64)
        {
            const auto previousPedalAmount = sustainPedalAmount;
            sustainPedalAmount = static_cast<double>(message.getControllerValue()) / 127.0;
            if (sustainPedalAmount != previousPedalAmount)
                bridgePortInverseResidualJacobianValid = false;
            for (auto& voice : voices)
            {
                if (!voice.active || voice.keyDown)
                    continue;
                voice.course.setDamperContactTarget(1.0 - sustainPedalAmount);
                if (sustainPedalAmount >= 1.0)
                    voice.samplesUntilRetire = 0;
                else if (previousPedalAmount >= 1.0 && voice.samplesUntilRetire == 0)
                    voice.samplesUntilRetire = static_cast<int>(currentSampleRate * 5.0);
            }
        }
        cursor = eventSample;
    }
    renderRange(cursor, numSamples);
    midi.clear();
}

void GameandAudioProcessor::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    processBlockImpl(buffer, midi);
}

void GameandAudioProcessor::processBlock(juce::AudioBuffer<double>& buffer, juce::MidiBuffer& midi)
{
    processBlockImpl(buffer, midi);
}

juce::AudioProcessorEditor* GameandAudioProcessor::createEditor()
{
    return new GameandAudioProcessorEditor(*this);
}

void GameandAudioProcessor::getStateInformation(juce::MemoryBlock& destData)
{
    destData.reset();
}

void GameandAudioProcessor::setStateInformation(const void*, int) {}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new GameandAudioProcessor();
}
