#include "CoupledPianoCourse.h"

#include <algorithm>
#include <cmath>

namespace gameand::physics
{
bool CoupledPianoCourse::prepare(const Parameters& parameters) noexcept
{
    prepared = false;
    const auto finite = [](double x) { return std::isfinite(x); };
    if (!finite(parameters.sampleRate) || parameters.sampleRate < 22050.0 || parameters.sampleRate > 384000.0
        || parameters.integrationOversampling < 1 || parameters.integrationOversampling > 16
        || parameters.stringCount < 1 || parameters.stringCount > maximumStrings
        || !finite(parameters.hammerMassKg) || parameters.hammerMassKg <= 0.0
        || !finite(parameters.hammerGapMetres) || parameters.hammerGapMetres <= 0.0
        || !finite(parameters.feltForceScaleNewtons) || parameters.feltForceScaleNewtons <= 0.0
        || !finite(parameters.feltCompressionScaleMetres) || parameters.feltCompressionScaleMetres <= 0.0
        || !finite(parameters.feltExponent) || parameters.feltExponent < 1.0 || parameters.feltExponent > 4.0
        || !finite(parameters.feltRelaxationSeconds) || parameters.feltRelaxationSeconds < 0.0
        || !finite(parameters.feltHysteresisRatio) || parameters.feltHysteresisRatio < 0.0
        || !finite(parameters.damperFallTimeSeconds) || parameters.damperFallTimeSeconds <= 0.0
        || !finite(parameters.damperLiftTimeSeconds) || parameters.damperLiftTimeSeconds <= 0.0
        || parameters.feltHysteresisRatio > 1.0
        || (parameters.feltHysteresisRatio > 0.0 && parameters.feltRelaxationSeconds <= 0.0)
        || !finite(parameters.bridgeMassKg) || parameters.bridgeMassKg <= 0.0
        || !finite(parameters.bridgeAngularFrequency) || parameters.bridgeAngularFrequency <= 0.0
        || !finite(parameters.bridgeLossPerSecond) || parameters.bridgeLossPerSecond < 0.0
        || parameters.boardModeCount > maximumBoardModes
        || !finite(parameters.bridgeContactStiffnessNPerM)
        || parameters.bridgeContactStiffnessNPerM < 0.0
        || !finite(parameters.bridgeContactDampingNsPerM)
        || parameters.bridgeContactDampingNsPerM < 0.0
        || (parameters.boardModeCount > 0
            && parameters.bridgeContactStiffnessNPerM <= 0.0))
        return false;

    p = parameters;
    for (auto& row : position) row.fill(0.0);
    for (auto& row : velocity) row.fill(0.0);
    for (auto& row : stiffness) row.fill(0.0);
    for (auto& row : damping) row.fill(0.0);
    for (auto& row : damperDecayRates) row.fill(0.0);
    for (auto& row : damperDampingCoefficient) row.fill(0.0);
    for (auto& row : damperDampingPerMass) row.fill(0.0);
    for (auto& row : modalMass) row.fill(0.0);
    for (auto& row : coupling) row.fill(0.0);
    for (auto& row : inverseModalMass) row.fill(0.0);
    for (auto& row : stiffnessPerMass) row.fill(0.0);
    for (auto& row : dampingPerMass) row.fill(0.0);
    for (auto& row : couplingPerMass) row.fill(0.0);
    for (auto& row : strikeShape) row.fill(0.0);
    for (auto& row : frequencies) row.fill(0.0);
    modeCounts.fill(0);
    feltMemory.fill(0.0);
    boardPosition.fill(0.0);
    boardVelocity.fill(0.0);
    boardOmega.fill(0.0);
    boardDamping.fill(0.0);
    boardMass.fill(0.0);
    boardShape.fill(0.0);

    double totalStringTensionOverLength = 0.0;
    double stringMassTotal = 0.0;
    double highestFrequency = 0.0;
    for (std::size_t s = 0; s < p.stringCount; ++s)
    {
        const auto& sp = p.strings[s];
        if (!finite(sp.lengthMetres) || sp.lengthMetres <= 0.05
            || !finite(sp.tensionNewtons) || sp.tensionNewtons <= 0.0
            || !finite(sp.linearDensityKgPerMetre) || sp.linearDensityKgPerMetre <= 0.0
            || !finite(sp.bendingStiffnessNm2) || sp.bendingStiffnessNm2 < 0.0
            || !finite(sp.sigma0PerSecond) || sp.sigma0PerSecond < 0.0
            || !finite(sp.sigma1MetresSquaredPerSecond) || sp.sigma1MetresSquaredPerSecond < 0.0
            || !finite(sp.strikePosition) || sp.strikePosition <= 0.0 || sp.strikePosition >= 1.0
            || !finite(sp.hammerRadiusMetres) || sp.hammerRadiusMetres < 0.001
            || sp.hammerRadiusMetres > 0.05
            || !finite(sp.detuningRatio) || sp.detuningRatio < 0.9 || sp.detuningRatio > 1.1
            || !finite(sp.damperPosition) || sp.damperPosition <= 0.0 || sp.damperPosition >= 1.0
            || !finite(sp.damperWidthMetres) || sp.damperWidthMetres < 0.0
            || !finite(sp.damperStrength) || sp.damperStrength < 0.0)
            return false;

        const auto mass = sp.linearDensityKgPerMetre * sp.lengthMetres;
        stringMassTotal += mass;
        totalStringTensionOverLength += sp.tensionNewtons / sp.lengthMetres;
        for (std::size_t n = 1; n <= maximumModesPerString; ++n)
        {
            const auto k = static_cast<double>(n) * pi / sp.lengthMetres;
            const auto omega2 = (sp.tensionNewtons / sp.linearDensityKgPerMetre) * k * k
                + (sp.bendingStiffnessNm2 / sp.linearDensityKgPerMetre) * k * k * k * k;
            const auto frequency = std::sqrt(omega2) * sp.detuningRatio / (2.0 * pi);
            if (!finite(frequency) || frequency >= p.sampleRate * 0.30)
                break;
            const auto i = modeCounts[s]++;
            const auto m = mass * 0.5;
            modalMass[s][i] = m;
            frequencies[s][i] = frequency;
            stiffness[s][i] = m * std::pow(2.0 * pi * frequency, 2.0);
            const auto sigma = sp.sigma0PerSecond
                + sp.sigma1MetresSquaredPerSecond * k * k;
            damping[s][i] = 2.0 * m * sigma;

            // A damper is a distributed dashpot, not a note-wide multiplier.
            // Average sin^2(k*pi*x/L) over the finite felt pad so partials with
            // a node beneath the pad are less damped but not spuriously exempt.
            if (sp.damperStrength > 0.0)
            {
                const auto impedance = std::sqrt(sp.tensionNewtons
                    * sp.linearDensityKgPerMetre);
                const auto dashpot = 2.0 * impedance * sp.damperStrength;
                const auto impedanceMatch = 2.0 * impedance
                    / (dashpot + 2.0 * impedance);
                const auto padCentre = sp.damperPosition * sp.lengthMetres;
                const auto padWidth = std::min(sp.damperWidthMetres,
                    2.0 * std::min(padCentre, sp.lengthMetres - padCentre));
                const auto padArgument = k * padWidth;
                const auto spatialAverage = padWidth > 1.0e-12
                    ? 0.5 - std::cos(2.0 * k * padCentre)
                        * std::sin(padArgument) / (2.0 * padArgument)
                    : std::pow(std::sin(k * padCentre), 2.0);
                damperDecayRates[s][i] = dashpot
                    / (sp.linearDensityKgPerMetre * sp.lengthMetres)
                    * std::max(0.0, spatialAverage)
                    * impedanceMatch * impedanceMatch;
            }
            damperDampingCoefficient[s][i] = 2.0 * m * damperDecayRates[s][i];
            coupling[s][i] = mass * ((n % 2 == 1) ? 1.0 : -1.0)
                / (static_cast<double>(n) * pi);
            inverseModalMass[s][i] = 1.0 / m;
            damperDampingPerMass[s][i] = damperDampingCoefficient[s][i] * inverseModalMass[s][i];
            stiffnessPerMass[s][i] = stiffness[s][i] * inverseModalMass[s][i];
            dampingPerMass[s][i] = damping[s][i] * inverseModalMass[s][i];
            couplingPerMass[s][i] = coupling[s][i] * inverseModalMass[s][i];
            strikeShape[s][i] = std::sin(static_cast<double>(n) * pi * sp.strikePosition);
            highestFrequency = std::max(highestFrequency, frequency);
        }
        if (modeCounts[s] < 1)
            return false;
    }

    bridgeEffectiveMass = p.bridgeMassKg + stringMassTotal / 3.0;
    schurComplement = bridgeEffectiveMass;
    for (std::size_t s = 0; s < p.stringCount; ++s)
        for (std::size_t n = 0; n < modeCounts[s]; ++n)
            schurComplement -= coupling[s][n] * coupling[s][n] / modalMass[s][n];
    if (!finite(schurComplement) || schurComplement <= 0.0)
        return false;

    bridgeStiffness = totalStringTensionOverLength
        + p.bridgeMassKg * p.bridgeAngularFrequency * p.bridgeAngularFrequency;
    bridgeDamping = 2.0 * p.bridgeMassKg * p.bridgeLossPerSecond;

    for (std::size_t i = 0; i < p.boardModeCount; ++i)
    {
        const auto& mode = p.boardModes[i];
        if (!finite(mode.frequencyHz) || mode.frequencyHz <= 0.0
            || mode.frequencyHz >= p.sampleRate * 0.45
            || !finite(mode.dampingRatio) || mode.dampingRatio < 0.0
            || !finite(mode.modalMassKg) || mode.modalMassKg <= 0.0
            || !finite(mode.bridgeShape) || std::abs(mode.bridgeShape) > 100.0)
            return false;
        boardOmega[i] = 2.0 * pi * mode.frequencyHz;
        boardDamping[i] = 2.0 * mode.dampingRatio * boardOmega[i];
        boardMass[i] = mode.modalMassKg;
        boardShape[i] = mode.bridgeShape;
        highestFrequency = std::max(highestFrequency, mode.frequencyHz);
    }

    if (p.bridgeContactStiffnessNPerM > 0.0)
    {
        auto inverseReducedMass = 1.0 / bridgeEffectiveMass;
        for (std::size_t i = 0; i < p.boardModeCount; ++i)
            inverseReducedMass += boardShape[i] * boardShape[i] / boardMass[i];
        const auto contactFrequency = std::sqrt(
            p.bridgeContactStiffnessNPerM * inverseReducedMass) / (2.0 * pi);
        highestFrequency = std::max(highestFrequency, contactFrequency);
    }

    // Keep the validated 0.10 cycles/sample accuracy ceiling. The
    // 0.125 experiment worsened the Windows twelve-note realtime result and
    // is rejected; performance work must target the modal hot loop rather
    // than relaxing the temporal resolution.
    constexpr double maximumSubstepCycles = 0.10;
    substeps = 1;
    while (highestFrequency / (p.sampleRate * static_cast<double>(substeps))
            > maximumSubstepCycles
        && substeps < 32)
        ++substeps;
    if (highestFrequency / (p.sampleRate * static_cast<double>(substeps))
        > maximumSubstepCycles)
        return false;
    substeps *= p.integrationOversampling;
    stepSeconds = 1.0 / (p.sampleRate * static_cast<double>(substeps));
    damperContactDecay = std::exp(-stepSeconds / p.damperFallTimeSeconds);
    damperLiftDecay = std::exp(-stepSeconds / p.damperLiftTimeSeconds);
    if (p.feltHysteresisRatio > 0.0)
    {
        const auto x = stepSeconds / p.feltRelaxationSeconds;
        feltMemoryOneMinusDecay = -std::expm1(-x);
        feltMemoryDecay = 1.0 - feltMemoryOneMinusDecay;
        feltMemoryRamp = 1.0 - feltMemoryOneMinusDecay / x;
    }
    else
    {
        feltMemoryDecay = 0.0;
        feltMemoryOneMinusDecay = 0.0;
        feltMemoryRamp = 0.0;
    }
    prepared = true;
    reset();
    return true;
}

void CoupledPianoCourse::reset() noexcept
{
    for (auto& row : position) row.fill(0.0);
    for (auto& row : velocity) row.fill(0.0);
    feltMemory.fill(0.0);
    damperContact = 1.0;
    damperContactTarget = 1.0;
    hammerPosition = -p.hammerGapMetres;
    hammerVelocity = 0.0;
    bridgePosition = bridgeVelocity = 0.0;
    externalBoardPortActive = false;
    externalBoardDisplacement = 0.0;
    externalBoardVelocity = 0.0;
    lastTotalHammerForce = 0.0;
    hammerActive = false;
    boardPosition.fill(0.0);
    boardVelocity.fill(0.0);
    lastBridgeContactForce = 0.0;
    lastBridgeContactForceSampleAverage = 0.0;
    lastBridgeContactCoursePortWork = 0.0;
    lastBridgeContactBoardPortWork = 0.0;
    lastBridgeContactRelativePortWork = 0.0;
    lastBridgeContactRelativeVelocity = 0.0;
    lastBridgeDriveForce = 0.0;
    lastSampleDissipation = {};
    lastSampleHammerContactEnergyAuditSnapshot = {};
    released = false;
}

void CoupledPianoCourse::release() noexcept
{
    if (prepared)
    {
        released = true;
        damperContactTarget = 1.0;
    }
}

void CoupledPianoCourse::setDamperContactTarget(double contact) noexcept
{
    if (prepared && std::isfinite(contact))
        damperContactTarget = std::clamp(contact, 0.0, 1.0);
}

void CoupledPianoCourse::strike(double hammerVelocityMetresPerSecond) noexcept
{
    if (!prepared || !std::isfinite(hammerVelocityMetresPerSecond)
        || hammerVelocityMetresPerSecond <= 0.0)
        return;
    reset();
    // The key action lifts the damper before hammer-string contact. Its
    // detailed action geometry is not yet solved; the release fall is modeled.
    damperContact = 0.0;
    damperContactTarget = 0.0;
    hammerVelocity = std::clamp(hammerVelocityMetresPerSecond, 0.01, 8.0);
    hammerActive = true;
}

double CoupledPianoCourse::stringAtStrike(const ModeArray& q, std::size_t s) const noexcept
{
    double y = p.strings[s].strikePosition * bridgePosition;
    for (std::size_t n = 0; n < modeCounts[s]; ++n)
        y += q[s][n] * strikeShape[s][n];
    return y;
}

double CoupledPianoCourse::contactHalfWidth(const ModeArray& q,
                                             std::size_t s) const noexcept
{
    if (s >= p.stringCount)
        return 0.0;
    const auto radius = p.strings[s].hammerRadiusMetres;
    // Circular hammer crown geometry: at felt indentation u, the half-width
    // of the contact patch is sqrt(2 R u - u^2). The centre displacement
    // determines compression; the spatial force is then averaged over this
    // symmetric contact segment.
    const auto compression = std::clamp(
        hammerPosition - stringAtStrike(q, s), 0.0, radius);
    return std::sqrt(std::max(0.0,
        2.0 * radius * compression - compression * compression));
}

void CoupledPianoCourse::evaluate(const ModeArray& q, const ModeArray& qv,
    const std::array<double, maximumStrings>& feltPower,
    double bridgeX, double bridgeV,
    const std::array<double, maximumBoardModes>& boardX,
    const std::array<double, maximumBoardModes>& boardV,
    const std::array<double, maximumStrings>& memory,
    ModeArray& qAcceleration, double& hammerAcceleration,
    double& bridgeAcceleration,
    std::array<double, maximumBoardModes>& boardAcceleration,
    double& totalContactForce, double& bridgeContactForce,
    double& bridgeContactRelativeVelocity,
    double& stringBridgeDriveForce) const noexcept
{
    double bridgeRhs = -bridgeStiffness * bridgeX - bridgeDamping * bridgeV;
    totalContactForce = 0.0;
    stringBridgeDriveForce = 0.0;
    double boardAtBridge = 0.0, boardVelocityAtBridge = 0.0;
    const auto hasDamperContact = damperContact > 0.0;
    for (std::size_t i = 0; i < p.boardModeCount; ++i)
    {
        boardAtBridge += boardShape[i] * boardX[i];
        boardVelocityAtBridge += boardShape[i] * boardV[i];
    }
    if (p.boardModeCount == 0 && externalBoardPortActive)
    {
        boardAtBridge = externalBoardDisplacement;
        boardVelocityAtBridge = externalBoardVelocity;
    }
    bridgeContactRelativeVelocity = (p.boardModeCount > 0 || externalBoardPortActive)
        ? bridgeV - boardVelocityAtBridge : 0.0;
    bridgeContactForce = (p.boardModeCount > 0 || externalBoardPortActive)
        ? p.bridgeContactStiffnessNPerM * (bridgeX - boardAtBridge)
            + p.bridgeContactDampingNsPerM * bridgeContactRelativeVelocity
        : 0.0;
    bridgeRhs -= bridgeContactForce;
    for (std::size_t i = 0; i < p.boardModeCount; ++i)
        boardAcceleration[i] = -boardOmega[i] * boardOmega[i] * boardX[i]
            - boardDamping[i] * boardV[i]
            + boardShape[i] * bridgeContactForce / boardMass[i];
    double contact[maximumStrings];
    // Stulov's A3/A6 examples explicitly model one string belonging to a
    // multi-string course. F0 is therefore a per-string contact law; the
    // shared hammer feels the sum of all string reactions. Dividing F0 by
    // stringCount would incorrectly hold total hammer force constant as
    // strings are added and under-excite 2/3-string courses.
    const auto perStringForceScale = p.feltForceScaleNewtons;
    for (std::size_t s = 0; s < p.stringCount; ++s)
    {
        contact[s] = 0.0;
        if (hammerActive)
        {
            const auto hereditaryForce = perStringForceScale
                * (feltPower[s] - p.feltHysteresisRatio * memory[s]);
            contact[s] = std::clamp(hereditaryForce, 0.0, 5000.0);
        }
        totalContactForce += contact[s];
        const auto hammerBridgeLoad = contact[s] * p.strings[s].strikePosition;
        stringBridgeDriveForce += hammerBridgeLoad;
    }

    hammerAcceleration = -totalContactForce / p.hammerMassKg;
    for (std::size_t s = 0; s < p.stringCount; ++s)
    {
        // Once hammer contact force is zero, the contact-patch sinc contributes
        // exactly zero. Skip its square-root/sine evaluation during free decay.
        const auto hasHammerContact = contact[s] > 0.0;
        const auto halfWidth = hasHammerContact ? contactHalfWidth(q, s) : 0.0;
        const auto evaluateMode = [&](std::size_t n) noexcept
        {
            const auto modalDamping = hasDamperContact
                ? damping[s][n] + damperDampingCoefficient[s][n] * damperContact
                : damping[s][n];
            double hammerModalForce = 0.0;
            if (hasHammerContact)
            {
                const auto waveNumber = static_cast<double>(n + 1) * pi
                    / p.strings[s].lengthMetres;
                const auto widthArgument = waveNumber * halfWidth;
                const auto widthAverage = std::abs(widthArgument) > 1.0e-12
                    ? std::sin(widthArgument) / widthArgument : 1.0;
                hammerModalForce = contact[s] * strikeShape[s][n] * widthAverage;
            }
            const auto net = hammerModalForce
                - stiffness[s][n] * q[s][n] - modalDamping * qv[s][n];
            qAcceleration[s][n] = net * inverseModalMass[s][n];
            return -couplingPerMass[s][n] * net;
        };

        if (!hasHammerContact)
        {
            // Common sustained-note path: with the hammer clear, each mode is
            // a linear oscillator even while the damper is falling. Precompute
            // the damper coefficient per unit modal mass, then evaluate its
            // time-varying contact multiplier without the generic contact
            // lambda, force-space conversion, or per-mode contact branch.
            // Every damping, bridge-coupling, and integration term is retained.
            double bridgeLoad0 = 0.0, bridgeLoad1 = 0.0;
            double bridgeLoad2 = 0.0, bridgeLoad3 = 0.0;
            std::size_t n = 0;
            for (; n + 3 < modeCounts[s]; n += 4)
            {
                const auto acceleration0 = -stiffnessPerMass[s][n] * q[s][n]
                    - (dampingPerMass[s][n] + damperDampingPerMass[s][n] * damperContact) * qv[s][n];
                const auto acceleration1 = -stiffnessPerMass[s][n + 1] * q[s][n + 1]
                    - (dampingPerMass[s][n + 1] + damperDampingPerMass[s][n + 1] * damperContact) * qv[s][n + 1];
                const auto acceleration2 = -stiffnessPerMass[s][n + 2] * q[s][n + 2]
                    - (dampingPerMass[s][n + 2] + damperDampingPerMass[s][n + 2] * damperContact) * qv[s][n + 2];
                const auto acceleration3 = -stiffnessPerMass[s][n + 3] * q[s][n + 3]
                    - (dampingPerMass[s][n + 3] + damperDampingPerMass[s][n + 3] * damperContact) * qv[s][n + 3];
                qAcceleration[s][n] = acceleration0;
                qAcceleration[s][n + 1] = acceleration1;
                qAcceleration[s][n + 2] = acceleration2;
                qAcceleration[s][n + 3] = acceleration3;
                bridgeLoad0 += -coupling[s][n] * acceleration0;
                bridgeLoad1 += -coupling[s][n + 1] * acceleration1;
                bridgeLoad2 += -coupling[s][n + 2] * acceleration2;
                bridgeLoad3 += -coupling[s][n + 3] * acceleration3;
            }
            for (; n < modeCounts[s]; ++n)
            {
                const auto acceleration = -stiffnessPerMass[s][n] * q[s][n]
                    - (dampingPerMass[s][n] + damperDampingPerMass[s][n] * damperContact) * qv[s][n];
                qAcceleration[s][n] = acceleration;
                switch (n & 3U)
                {
                    case 0: bridgeLoad0 += -coupling[s][n] * acceleration; break;
                    case 1: bridgeLoad1 += -coupling[s][n] * acceleration; break;
                    case 2: bridgeLoad2 += -coupling[s][n] * acceleration; break;
                    default: bridgeLoad3 += -coupling[s][n] * acceleration; break;
                }
            }
            stringBridgeDriveForce += (bridgeLoad0 + bridgeLoad1)
                                    + (bridgeLoad2 + bridgeLoad3);
        }
        else
        {
            // Contact-aware path retains the full hereditary hammer and
            // distributed damper forces for the modes where they are active.
            double bridgeLoad0 = 0.0, bridgeLoad1 = 0.0;
            double bridgeLoad2 = 0.0, bridgeLoad3 = 0.0;
            std::size_t n = 0;
            for (; n + 3 < modeCounts[s]; n += 4)
            {
                bridgeLoad0 += evaluateMode(n);
                bridgeLoad1 += evaluateMode(n + 1);
                bridgeLoad2 += evaluateMode(n + 2);
                bridgeLoad3 += evaluateMode(n + 3);
            }
            for (; n < modeCounts[s]; ++n)
            {
                switch (n & 3U)
                {
                    case 0: bridgeLoad0 += evaluateMode(n); break;
                    case 1: bridgeLoad1 += evaluateMode(n); break;
                    case 2: bridgeLoad2 += evaluateMode(n); break;
                    default: bridgeLoad3 += evaluateMode(n); break;
                }
            }
            stringBridgeDriveForce += (bridgeLoad0 + bridgeLoad1)
                                    + (bridgeLoad2 + bridgeLoad3);
        }
    }
    // Accumulate all string-to-bridge loads in one reduction, then add the
    // aggregate once to the bridge RHS. This preserves every force term while
    // removing a second dependent scalar accumulation from the modal hot loop.
    bridgeRhs += stringBridgeDriveForce;
    bridgeAcceleration = bridgeRhs / schurComplement;
    for (std::size_t s = 0; s < p.stringCount; ++s)
        for (std::size_t n = 0; n < modeCounts[s]; ++n)
            qAcceleration[s][n] -= couplingPerMass[s][n] * bridgeAcceleration;
}

double CoupledPianoCourse::renderOneSample() noexcept
{
    if (!prepared)
        return 0.0;
    ModeArray a0, a1;
    std::array<double, maximumBoardModes> boardA0, boardA1;
    double h0, h1, b0, b1;
    double f0, f1, contact0, contact1;
    double drive0, drive1;
    double contactRelativeVelocity0, contactRelativeVelocity1;
    const auto feltPowerAtCurrentState = [&]() noexcept
    {
        std::array<double, maximumStrings> power {};
        if (hammerActive)
            for (std::size_t s = 0; s < p.stringCount; ++s)
            {
                const auto compression = std::max(0.0,
                    hammerPosition - stringAtStrike(position, s));
                const auto normalized = compression / p.feltCompressionScaleMetres;
                power[s] = normalized > 0.0
                    ? std::pow(normalized, p.feltExponent) : 0.0;
            }
        return power;
    };
    // Return the exact board-port velocity supplied to evaluate(). Reconstructing
    // it as v_course - (v_course - v_board) loses significant digits when the
    // board velocity is small relative to the moving bridge. The port velocity
    // is already available from the external state or the internal modal bank.
    const auto boardPortVelocityAtCurrentState = [&]() noexcept
    {
        if (p.boardModeCount > 0)
        {
            double value = 0.0;
            for (std::size_t i = 0; i < p.boardModeCount; ++i)
                value += boardShape[i] * boardVelocity[i];
            return value;
        }
        return externalBoardPortActive ? externalBoardVelocity : 0.0;
    };
    const auto feltMemoryRelaxationPowerAtCurrentState = [&](
        const std::array<double, maximumStrings>& feltPower) noexcept
    {
        if (!(p.feltHysteresisRatio > 0.0))
            return 0.0;
        const auto inverseExponent = 1.0 / p.feltExponent;
        const auto scale = p.feltForceScaleNewtons
            * p.feltCompressionScaleMetres * p.feltHysteresisRatio
            / p.feltRelaxationSeconds;
        double power = 0.0;
        for (std::size_t s = 0; s < p.stringCount; ++s)
        {
            const auto input = std::max(0.0, feltPower[s]); // u^p
            const auto memory = std::max(0.0, feltMemory[s]); // z
            const auto compression = input > 0.0
                ? std::pow(input, inverseExponent) : 0.0;
            const auto memoryCompression = memory > 0.0
                ? std::pow(memory, inverseExponent) : 0.0;
            // From the stored hereditary felt free energy,
            // -dE/dz * z_dot = F0*deltaScale*epsilon/tau
            //   * (u-z^(1/p)) * (u^p-z), which is non-negative.
            const auto relaxationProduct = (compression - memoryCompression)
                * (input - memory);
            power += scale * std::max(0.0, relaxationProduct);
        }
        return power;
    };
    const auto hammerContactEnergyMismatchPowersAtCurrentState = [&](
        const std::array<double, maximumStrings>& feltPower) noexcept
    {
        std::array<double, 2> powers {};
        if (!hammerActive)
            return powers;

        for (std::size_t s = 0; s < p.stringCount; ++s)
        {
            const auto rawContactForce = p.feltForceScaleNewtons
                * (feltPower[s] - p.feltHysteresisRatio * feltMemory[s]);
            const auto appliedContactForce = std::clamp(rawContactForce, 0.0, 5000.0);
            auto centreCompressionVelocity = hammerVelocity
                - p.strings[s].strikePosition * bridgeVelocity;
            for (std::size_t n = 0; n < modeCounts[s]; ++n)
                centreCompressionVelocity -= strikeShape[s][n] * velocity[s][n];
            powers[1] += (rawContactForce - appliedContactForce)
                * centreCompressionVelocity;

            if (appliedContactForce > 0.0)
            {
                const auto halfWidth = contactHalfWidth(position, s);
                for (std::size_t n = 0; n < modeCounts[s]; ++n)
                {
                    const auto waveNumber = static_cast<double>(n + 1) * pi
                        / p.strings[s].lengthMetres;
                    const auto widthArgument = waveNumber * halfWidth;
                    const auto widthAverage = std::abs(widthArgument) > 1.0e-12
                        ? std::sin(widthArgument) / widthArgument : 1.0;
                    const auto centreShape = strikeShape[s][n];
                    powers[0] += appliedContactForce
                        * (centreShape * widthAverage - centreShape)
                        * velocity[s][n];
                }
            }
        }
        return powers;
    };
    DissipationWorkBreakdown dissipationWork {};
    HammerContactEnergyAudit hammerContactEnergyAudit {};
    double bridgeContactForceTimeIntegral = 0.0;
    double bridgeContactCourseWorkIntegral = 0.0;
    double bridgeContactBoardWorkIntegral = 0.0;
    double bridgeContactRelativeWorkIntegral = 0.0;
    for (int step = 0; step < substeps; ++step)
    {
        const auto damperDecay = damperContactTarget > damperContact
            ? damperContactDecay : damperLiftDecay;
        damperContact = damperContactTarget
            + (damperContact - damperContactTarget) * damperDecay;
        const auto feltInput0 = feltPowerAtCurrentState();
        const auto bridgeVelocity0 = bridgeVelocity;
        const auto boardVelocity0 = boardPortVelocityAtCurrentState();
        evaluate(position, velocity, feltInput0,
            bridgePosition, bridgeVelocity, boardPosition, boardVelocity,
            feltMemory, a0, h0, b0, boardA0, f0, contact0,
            contactRelativeVelocity0, drive0);
        const auto half = 0.5 * stepSeconds;
        double stringDampingPower0 = 0.0;
        double bridgeDampingPower0 = 0.0;
        double internalBoardDampingPower0 = 0.0;
        const auto contactDashpotPower0 = dissipationLedgerEnabled
            ? p.bridgeContactDampingNsPerM * contactRelativeVelocity0
                * contactRelativeVelocity0 : 0.0;
        const auto feltMemoryRelaxationPower0 = dissipationLedgerEnabled
            ? feltMemoryRelaxationPowerAtCurrentState(feltInput0) : 0.0;
        const auto hammerContactMismatchPower0 = dissipationLedgerEnabled
            ? hammerContactEnergyMismatchPowersAtCurrentState(feltInput0)
            : std::array<double, 2> {};
        if (dissipationLedgerEnabled)
            bridgeDampingPower0 = bridgeDamping
                * bridgeVelocity0 * bridgeVelocity0;
        hammerVelocity += half * h0;
        hammerPosition += stepSeconds * hammerVelocity;
        bridgeVelocity += half * b0;
        bridgePosition += stepSeconds * bridgeVelocity;
        for (std::size_t s = 0; s < p.stringCount; ++s)
            for (std::size_t n = 0; n < modeCounts[s]; ++n)
            {
                if (dissipationLedgerEnabled)
                {
                    const auto dampingCoefficient = damping[s][n]
                        + damperDampingCoefficient[s][n] * damperContact;
                    stringDampingPower0 += dampingCoefficient
                        * velocity[s][n] * velocity[s][n];
                }
                velocity[s][n] += half * a0[s][n];
                position[s][n] += stepSeconds * velocity[s][n];
            }
        for (std::size_t i = 0; i < p.boardModeCount; ++i)
        {
            if (dissipationLedgerEnabled)
                internalBoardDampingPower0 += boardMass[i] * boardDamping[i]
                    * boardVelocity[i] * boardVelocity[i];
            boardVelocity[i] += half * boardA0[i];
            boardPosition[i] += stepSeconds * boardVelocity[i];
        }

        const auto feltPower1 = feltPowerAtCurrentState();
        if (p.feltHysteresisRatio > 0.0)
            for (std::size_t s = 0; s < p.stringCount; ++s)
            {
                feltMemory[s] = feltMemoryDecay * feltMemory[s]
                    + feltMemoryOneMinusDecay * feltInput0[s]
                    + feltMemoryRamp * (feltPower1[s] - feltInput0[s]);
                if (!std::isfinite(feltMemory[s]) || feltMemory[s] < 0.0)
                    feltMemory[s] = 0.0;
            }
        evaluate(position, velocity, feltPower1,
            bridgePosition, bridgeVelocity, boardPosition, boardVelocity,
            feltMemory, a1, h1, b1, boardA1, f1, contact1,
            contactRelativeVelocity1, drive1);
        bridgeContactForceTimeIntegral += 0.5 * (contact0 + contact1) * stepSeconds;
        // Integrate the power-conjugate interface variables at the same
        // internal substep endpoints used by the mechanics integrator. The
        // signs follow evaluate(): -F acts on the course bridge and +F acts
        // on the soundboard. Read the exact board state used by evaluate()
        // directly instead of subtracting two nearly equal bridge velocities.
        const auto boardVelocity1 = boardPortVelocityAtCurrentState();
        bridgeContactCourseWorkIntegral -= 0.5
            * (contact0 * bridgeVelocity0 + contact1 * bridgeVelocity) * stepSeconds;
        bridgeContactBoardWorkIntegral += 0.5
            * (contact0 * boardVelocity0 + contact1 * boardVelocity1) * stepSeconds;
        bridgeContactRelativeWorkIntegral += 0.5
            * (contact0 * contactRelativeVelocity0
                + contact1 * contactRelativeVelocity1) * stepSeconds;
        hammerVelocity += half * h1;
        bridgeVelocity += half * b1;
        double stringDampingPower1 = 0.0;
        double internalBoardDampingPower1 = 0.0;
        for (std::size_t s = 0; s < p.stringCount; ++s)
            for (std::size_t n = 0; n < modeCounts[s]; ++n)
            {
                velocity[s][n] += half * a1[s][n];
                if (dissipationLedgerEnabled)
                {
                    const auto dampingCoefficient = damping[s][n]
                        + damperDampingCoefficient[s][n] * damperContact;
                    stringDampingPower1 += dampingCoefficient
                        * velocity[s][n] * velocity[s][n];
                }
            }
        for (std::size_t i = 0; i < p.boardModeCount; ++i)
        {
            boardVelocity[i] += half * boardA1[i];
            if (dissipationLedgerEnabled)
                internalBoardDampingPower1 += boardMass[i] * boardDamping[i]
                    * boardVelocity[i] * boardVelocity[i];
        }
        if (dissipationLedgerEnabled)
        {
            const auto bridgeDampingPower1 =
                bridgeDamping * bridgeVelocity * bridgeVelocity;
            const auto relativeVelocityEnd =
                bridgeVelocity - boardPortVelocityAtCurrentState();
            const auto contactDashpotPower1 =
                p.bridgeContactDampingNsPerM
                * relativeVelocityEnd * relativeVelocityEnd;
            const auto feltMemoryRelaxationPower1 =
                feltMemoryRelaxationPowerAtCurrentState(feltPower1);
            const auto hammerContactMismatchPower1 =
                hammerContactEnergyMismatchPowersAtCurrentState(feltPower1);
            hammerContactEnergyAudit.finitePatchModalForceMismatchWorkJoules +=
                0.5 * (hammerContactMismatchPower0[0]
                    + hammerContactMismatchPower1[0]) * stepSeconds;
            hammerContactEnergyAudit.unilateralContactForceMismatchWorkJoules +=
                0.5 * (hammerContactMismatchPower0[1]
                    + hammerContactMismatchPower1[1]) * stepSeconds;
            const auto integratePower = [this](double power0,
                                             double power1) noexcept
            {
                return 0.5 * (power0 + power1) * stepSeconds;
            };
            dissipationWork.stringModalDampingJoules +=
                integratePower(stringDampingPower0, stringDampingPower1);
            dissipationWork.bridgeDampingJoules +=
                integratePower(bridgeDampingPower0, bridgeDampingPower1);
            dissipationWork.internalBoardModalDampingJoules +=
                integratePower(internalBoardDampingPower0,
                               internalBoardDampingPower1);
            dissipationWork.bridgeContactDashpotJoules +=
                integratePower(contactDashpotPower0, contactDashpotPower1);
            dissipationWork.feltMemoryRelaxationJoules +=
                integratePower(feltMemoryRelaxationPower0,
                               feltMemoryRelaxationPower1);
        }
        const auto previousHammerForce = lastTotalHammerForce;
        lastTotalHammerForce = f1;
        lastBridgeContactForce = contact1;
        lastBridgeContactRelativeVelocity = contactRelativeVelocity1;
        lastBridgeDriveForce = drive1;
        // Do not mistake the initial pre-impact zero-force interval for
        // separation. Once contact has carried force, a subsequent zero-force
        // substep means the hammer has physically left the string(s); this
        // remains valid even if the absolute hammer coordinate is negative.
        if (hammerActive && previousHammerForce > 0.0 && f1 <= 0.0)
        {
            if (dissipationLedgerEnabled)
            {
                const auto feltScale = p.feltForceScaleNewtons
                    * p.feltCompressionScaleMetres;
                for (std::size_t s = 0; s < p.stringCount; ++s)
                {
                    const auto compression = std::max(0.0,
                        hammerPosition - stringAtStrike(position, s))
                        / p.feltCompressionScaleMetres;
                    const auto memory = std::max(0.0, feltMemory[s]);
                    const auto exponent = p.feltExponent;
                    const auto memoryPotential = p.feltHysteresisRatio
                        * exponent / (exponent + 1.0)
                        * std::pow(memory, (exponent + 1.0) / exponent);
                    const auto potentialBeforeRelease = feltScale
                        * (std::pow(compression, exponent + 1.0)
                                / (exponent + 1.0)
                            - p.feltHysteresisRatio * compression * memory
                            + memoryPotential);
                    const auto potentialAfterRelease = feltScale * memoryPotential;
                    hammerContactEnergyAudit.feltPotentialRemovedAtForceSeparationJoules +=
                        potentialBeforeRelease - potentialAfterRelease;
                }
            }
            hammerActive = false;
        }
    }
    const auto outputSampleSeconds = stepSeconds * static_cast<double>(substeps);
    lastBridgeContactForceSampleAverage = outputSampleSeconds > 0.0
        ? bridgeContactForceTimeIntegral / outputSampleSeconds : 0.0;
    lastBridgeContactCoursePortWork = bridgeContactCourseWorkIntegral;
    // In the production external-board path, the port velocity is held
    // constant over this output sample. Use the already-integrated contact
    // force impulse multiplied once by that exact port velocity. This is
    // algebraically identical to the substep quadrature, but avoids a second
    // sequence of tiny force*velocity additions whose rounding differs from
    // the shared board's sample-average-force work calculation.
    lastBridgeContactBoardPortWork =
        p.boardModeCount == 0 && externalBoardPortActive
            ? bridgeContactForceTimeIntegral * externalBoardVelocity
            : bridgeContactBoardWorkIntegral;
    lastBridgeContactRelativePortWork = bridgeContactRelativeWorkIntegral;
    lastSampleDissipation = dissipationWork;
    lastSampleHammerContactEnergyAuditSnapshot = hammerContactEnergyAudit;
    return std::isfinite(bridgeVelocity) ? bridgeVelocity : 0.0;
}

void CoupledPianoCourse::setDissipationLedgerEnabled(bool enabled) noexcept
{
    dissipationLedgerEnabled = enabled;
    if (!enabled)
    {
        lastSampleDissipation = {};
        lastSampleHammerContactEnergyAuditSnapshot = {};
    }
}

double CoupledPianoCourse::storedEnergyJoules() const noexcept
{
    if (!prepared)
        return 0.0;
    double e = 0.5 * p.hammerMassKg * hammerVelocity * hammerVelocity
        + 0.5 * bridgeEffectiveMass * bridgeVelocity * bridgeVelocity
        + 0.5 * bridgeStiffness * bridgePosition * bridgePosition;
    double boardAtBridge = 0.0;
    for (std::size_t i = 0; i < p.boardModeCount; ++i)
    {
        const auto omega = boardOmega[i];
        e += 0.5 * boardMass[i] * boardVelocity[i] * boardVelocity[i]
            + 0.5 * boardMass[i] * omega * omega
                * boardPosition[i] * boardPosition[i];
        boardAtBridge += boardShape[i] * boardPosition[i];
    }
    // The external production port has no private board modal bank, but
    // its interface spring still stores recoverable energy. Include that
    // potential using the same held board displacement used by evaluate().
    if (p.boardModeCount == 0 && externalBoardPortActive)
        boardAtBridge = externalBoardDisplacement;
    if (p.boardModeCount > 0 || externalBoardPortActive)
    {
        const auto relative = bridgePosition - boardAtBridge;
        e += 0.5 * p.bridgeContactStiffnessNPerM * relative * relative;
    }
    for (std::size_t s = 0; s < p.stringCount; ++s)
    {
        for (std::size_t n = 0; n < modeCounts[s]; ++n)
        {
            e += 0.5 * modalMass[s][n] * velocity[s][n] * velocity[s][n]
                + coupling[s][n] * velocity[s][n] * bridgeVelocity
                + 0.5 * stiffness[s][n] * position[s][n] * position[s][n];
        }
        const auto compression = hammerActive
            ? std::max(0.0, hammerPosition - stringAtStrike(position, s))
                / p.feltCompressionScaleMetres : 0.0;
        const auto power = p.feltExponent;
        const auto memory = std::max(0.0, feltMemory[s]);
        // Each string has its own felt contact patch; sum the stored
        // hereditary free energy over strings without diluting F0 by course
        // cardinality.
        const auto perStringScale = p.feltForceScaleNewtons
            * p.feltCompressionScaleMetres;
        // The elastic felt contact stores recoverable compression energy
        // even when hereditary hysteresis is disabled. Omitting this term
        // makes the lossless energy ledger incomplete precisely for the
        // default epsilon=0 contact law. The memory correction is zero when
        // hysteresis is disabled, so the complete potential is safe to add
        // unconditionally.
        e += perStringScale * (
            std::pow(compression, power + 1.0) / (power + 1.0)
            - p.feltHysteresisRatio * compression * memory
            + p.feltHysteresisRatio * power / (power + 1.0)
                * std::pow(memory, (power + 1.0) / power));
    }
    return std::isfinite(e) ? e : 0.0;
}

bool CoupledPianoCourse::copyDynamicStateFrom(
    const CoupledPianoCourse& source) noexcept
{
    if (!prepared || !source.prepared
        || p.stringCount != source.p.stringCount
        || p.boardModeCount != source.p.boardModeCount
        || substeps != source.substeps)
        return false;

    position = source.position;
    velocity = source.velocity;
    feltMemory = source.feltMemory;
    boardPosition = source.boardPosition;
    boardVelocity = source.boardVelocity;
    hammerPosition = source.hammerPosition;
    hammerVelocity = source.hammerVelocity;
    bridgePosition = source.bridgePosition;
    bridgeVelocity = source.bridgeVelocity;
    lastTotalHammerForce = source.lastTotalHammerForce;
    lastBridgeContactForce = source.lastBridgeContactForce;
    lastBridgeContactForceSampleAverage = source.lastBridgeContactForceSampleAverage;
    lastBridgeContactCoursePortWork = source.lastBridgeContactCoursePortWork;
    lastBridgeContactBoardPortWork = source.lastBridgeContactBoardPortWork;
    lastBridgeContactRelativePortWork = source.lastBridgeContactRelativePortWork;
    lastBridgeContactRelativeVelocity = source.lastBridgeContactRelativeVelocity;
    lastBridgeDriveForce = source.lastBridgeDriveForce;
    lastSampleDissipation = source.lastSampleDissipation;
    lastSampleHammerContactEnergyAuditSnapshot = source.lastSampleHammerContactEnergyAuditSnapshot;
    released = source.released;
    damperContact = source.damperContact;
    damperContactTarget = source.damperContactTarget;
    externalBoardPortActive = source.externalBoardPortActive;
    externalBoardDisplacement = source.externalBoardDisplacement;
    externalBoardVelocity = source.externalBoardVelocity;
    hammerActive = source.hammerActive;
    return true;
}

void CoupledPianoCourse::setExternalBoardPortState(double displacementMetres,
                                                    double velocityMetresPerSecond) noexcept
{
    if (!prepared || !std::isfinite(displacementMetres)
        || !std::isfinite(velocityMetresPerSecond))
    {
        externalBoardPortActive = false;
        externalBoardDisplacement = 0.0;
        externalBoardVelocity = 0.0;
        return;
    }
    externalBoardDisplacement = displacementMetres;
    externalBoardVelocity = velocityMetresPerSecond;
    externalBoardPortActive = true;
}

double CoupledPianoCourse::boardPointDisplacementMetres() const noexcept
{
    if (p.boardModeCount == 0)
        return externalBoardPortActive ? externalBoardDisplacement : 0.0;
    double value = 0.0;
    for (std::size_t i = 0; i < p.boardModeCount; ++i)
        value += boardShape[i] * boardPosition[i];
    return std::isfinite(value) ? value : 0.0;
}

double CoupledPianoCourse::boardPointVelocityMetresPerSecond() const noexcept
{
    if (p.boardModeCount == 0)
        return externalBoardPortActive ? externalBoardVelocity : 0.0;
    double value = 0.0;
    for (std::size_t i = 0; i < p.boardModeCount; ++i)
        value += boardShape[i] * boardVelocity[i];
    return std::isfinite(value) ? value : 0.0;
}

std::size_t CoupledPianoCourse::activeModes(std::size_t s) const noexcept
{
    return s < p.stringCount ? modeCounts[s] : 0;
}

double CoupledPianoCourse::modalFrequencyHz(std::size_t s, std::size_t n) const noexcept
{
    return prepared && s < p.stringCount && n < modeCounts[s] ? frequencies[s][n] : 0.0;
}

double CoupledPianoCourse::hammerContactHalfWidthMetres(std::size_t s) const noexcept
{
    return prepared && s < p.stringCount ? contactHalfWidth(position, s) : 0.0;
}

double CoupledPianoCourse::modalDamperDecayRatePerSecond(
    std::size_t s, std::size_t n) const noexcept
{
    return prepared && s < p.stringCount && n < modeCounts[s]
        ? damperDecayRates[s][n] : 0.0;
}

double CoupledPianoCourse::modalHammerForceShape(std::size_t s, std::size_t n) const noexcept
{
    if (!prepared || s >= p.stringCount || n >= modeCounts[s])
        return 0.0;
    const auto waveNumber = static_cast<double>(n + 1) * pi / p.strings[s].lengthMetres;
    const auto argument = waveNumber * contactHalfWidth(position, s);
    const auto average = std::abs(argument) > 1.0e-12
        ? std::sin(argument) / argument : 1.0;
    return strikeShape[s][n] * average;
}
} // namespace gameand::physics
