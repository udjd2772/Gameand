#include "CoupledPianoCourse.h"

#include <algorithm>
#include <cmath>

namespace gameand::physics
{
bool CoupledPianoCourse::prepare(const Parameters& parameters) noexcept
{
    prepared = false;
    const auto finite = [](double x) { return std::isfinite(x); };
    if (!finite(parameters.sampleRate) || parameters.sampleRate < 22050.0 || parameters.sampleRate > 192000.0
        || parameters.integrationOversampling < 1 || parameters.integrationOversampling > 16
        || parameters.stringCount < 1 || parameters.stringCount > maximumStrings
        || parameters.modeLimit < 2 || parameters.modeLimit > maximumModesPerString
        || !finite(parameters.hammerMassKg) || parameters.hammerMassKg <= 0.0
        || !finite(parameters.hammerGapMetres) || parameters.hammerGapMetres <= 0.0
        || !finite(parameters.feltStiffnessNPerM) || parameters.feltStiffnessNPerM <= 0.0
        || !finite(parameters.feltExponent) || parameters.feltExponent < 1.0 || parameters.feltExponent > 4.0
        || !finite(parameters.bridgeMassKg) || parameters.bridgeMassKg <= 0.0
        || !finite(parameters.bridgeAngularFrequency) || parameters.bridgeAngularFrequency <= 0.0
        || !finite(parameters.bridgeLossPerSecond) || parameters.bridgeLossPerSecond < 0.0
        || !finite(parameters.damperPositionFraction) || parameters.damperPositionFraction <= 0.0
        || parameters.damperPositionFraction >= 1.0
        || !finite(parameters.damperDampingNsPerM) || parameters.damperDampingNsPerM < 0.0)
        return false;

    p = parameters;
    for (auto& row : position) row.fill(0.0);
    for (auto& row : velocity) row.fill(0.0);
    for (auto& row : stiffness) row.fill(0.0);
    for (auto& row : damping) row.fill(0.0);
    for (auto& row : modalMass) row.fill(0.0);
    for (auto& row : coupling) row.fill(0.0);
    for (auto& row : strikeShape) row.fill(0.0);
    for (auto& row : damperShape) row.fill(0.0);
    for (auto& row : frequencies) row.fill(0.0);
    modeCounts.fill(0);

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
            || !finite(sp.detuningRatio) || sp.detuningRatio < 0.9 || sp.detuningRatio > 1.1)
            return false;

        const auto mass = sp.linearDensityKgPerMetre * sp.lengthMetres;
        stringMassTotal += mass;
        totalStringTensionOverLength += sp.tensionNewtons / sp.lengthMetres;
        for (std::size_t n = 1; n <= p.modeLimit; ++n)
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
            coupling[s][i] = mass * ((n % 2 == 1) ? 1.0 : -1.0)
                / (static_cast<double>(n) * pi);
            strikeShape[s][i] = std::sin(static_cast<double>(n) * pi * sp.strikePosition);
            damperShape[s][i] = std::sin(static_cast<double>(n) * pi
                * p.damperPositionFraction);
            highestFrequency = std::max(highestFrequency, frequency);
        }
        if (modeCounts[s] < 2)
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

    substeps = 1;
    while (highestFrequency / (p.sampleRate * static_cast<double>(substeps)) > 0.06
        && substeps < 32)
        ++substeps;
    if (highestFrequency / (p.sampleRate * static_cast<double>(substeps)) > 0.06)
        return false;
    substeps *= p.integrationOversampling;
    stepSeconds = 1.0 / (p.sampleRate * static_cast<double>(substeps));
    prepared = true;
    reset();
    return true;
}

void CoupledPianoCourse::reset() noexcept
{
    for (auto& row : position) row.fill(0.0);
    for (auto& row : velocity) row.fill(0.0);
    hammerPosition = -p.hammerGapMetres;
    hammerVelocity = 0.0;
    bridgePosition = bridgeVelocity = 0.0;
    lastTotalHammerForce = 0.0;
    lastBridgeDriveForce = 0.0;
    hammerActive = false;
    damperEngaged = false;
}

void CoupledPianoCourse::strike(double hammerVelocityMetresPerSecond) noexcept
{
    if (!prepared || !std::isfinite(hammerVelocityMetresPerSecond)
        || hammerVelocityMetresPerSecond <= 0.0)
        return;
    reset();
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

void CoupledPianoCourse::release() noexcept
{
    if (prepared)
        damperEngaged = true;
}

void CoupledPianoCourse::evaluate(const ModeArray& q, const ModeArray& qv,
    double hammerX, double hammerV, double bridgeX, double bridgeV,
    ModeArray& qAcceleration, double& hammerAcceleration,
    double& bridgeAcceleration, double& totalContactForce,
    double& bridgeDriveForce) const noexcept
{
    (void) hammerV;
    double bridgeRhs = -bridgeStiffness * bridgeX - bridgeDamping * bridgeV;
    totalContactForce = 0.0;
    double contact[maximumStrings] {};
    for (std::size_t s = 0; s < p.stringCount; ++s)
    {
        double y = p.strings[s].strikePosition * bridgeX;
        for (std::size_t n = 0; n < modeCounts[s]; ++n)
            y += q[s][n] * strikeShape[s][n];
        const auto compression = hammerActive ? hammerX - y : 0.0;
        if (compression > 0.0)
            contact[s] = p.feltStiffnessNPerM
                * std::pow(compression, p.feltExponent);
        totalContactForce += contact[s];
        bridgeRhs += contact[s] * p.strings[s].strikePosition;
    }

    hammerAcceleration = -totalContactForce / p.hammerMassKg;
    for (std::size_t s = 0; s < p.stringCount; ++s)
    {
        for (std::size_t n = 0; n < modeCounts[s]; ++n)
        {
            const auto damperLoss = damperEngaged
                ? p.damperDampingNsPerM * damperShape[s][n] * damperShape[s][n] * qv[s][n]
                : 0.0;
            const auto net = contact[s] * strikeShape[s][n]
                - stiffness[s][n] * q[s][n] - damping[s][n] * qv[s][n]
                - damperLoss;
            bridgeRhs -= coupling[s][n] / modalMass[s][n] * net;
            qAcceleration[s][n] = net / modalMass[s][n];
        }
    }
    bridgeDriveForce = bridgeRhs + bridgeStiffness * bridgeX + bridgeDamping * bridgeV;
    bridgeAcceleration = bridgeRhs / schurComplement;
    for (std::size_t s = 0; s < p.stringCount; ++s)
        for (std::size_t n = 0; n < modeCounts[s]; ++n)
            qAcceleration[s][n] -= coupling[s][n] / modalMass[s][n] * bridgeAcceleration;
}

double CoupledPianoCourse::renderOneSample() noexcept
{
    if (!prepared)
        return 0.0;
    ModeArray a0, a1;
    double h0 = 0.0, h1 = 0.0, b0 = 0.0, b1 = 0.0, f0 = 0.0, f1 = 0.0;
    double drive0 = 0.0, drive1 = 0.0, accumulatedDrive = 0.0;
    for (int step = 0; step < substeps; ++step)
    {
        evaluate(position, velocity, hammerPosition, hammerVelocity,
            bridgePosition, bridgeVelocity, a0, h0, b0, f0, drive0);
        const auto half = 0.5 * stepSeconds;
        hammerVelocity += half * h0;
        hammerPosition += stepSeconds * hammerVelocity;
        bridgeVelocity += half * b0;
        bridgePosition += stepSeconds * bridgeVelocity;
        for (std::size_t s = 0; s < p.stringCount; ++s)
            for (std::size_t n = 0; n < modeCounts[s]; ++n)
            {
                velocity[s][n] += half * a0[s][n];
                position[s][n] += stepSeconds * velocity[s][n];
            }

        evaluate(position, velocity, hammerPosition, hammerVelocity,
            bridgePosition, bridgeVelocity, a1, h1, b1, f1, drive1);
        accumulatedDrive += 0.5 * (drive0 + drive1);
        hammerVelocity += half * h1;
        bridgeVelocity += half * b1;
        for (std::size_t s = 0; s < p.stringCount; ++s)
            for (std::size_t n = 0; n < modeCounts[s]; ++n)
                velocity[s][n] += half * a1[s][n];
        lastTotalHammerForce = f1;
        if (hammerActive && f1 <= 0.0 && hammerPosition > 0.0)
            hammerActive = false;
    }
    lastBridgeDriveForce = accumulatedDrive / static_cast<double>(substeps);
    return std::isfinite(bridgeVelocity) ? bridgeVelocity : 0.0;
}

double CoupledPianoCourse::storedEnergyJoules() const noexcept
{
    if (!prepared)
        return 0.0;
    double e = 0.5 * p.hammerMassKg * hammerVelocity * hammerVelocity
        + 0.5 * bridgeEffectiveMass * bridgeVelocity * bridgeVelocity
        + 0.5 * bridgeStiffness * bridgePosition * bridgePosition;
    for (std::size_t s = 0; s < p.stringCount; ++s)
    {
        for (std::size_t n = 0; n < modeCounts[s]; ++n)
        {
            e += 0.5 * modalMass[s][n] * velocity[s][n] * velocity[s][n]
                + coupling[s][n] * velocity[s][n] * bridgeVelocity
                + 0.5 * stiffness[s][n] * position[s][n] * position[s][n];
        }
        const auto compression = hammerActive
            ? hammerPosition - stringAtStrike(position, s) : 0.0;
        if (compression > 0.0)
            e += p.feltStiffnessNPerM * std::pow(compression, p.feltExponent + 1.0)
                / (p.feltExponent + 1.0);
    }
    return std::isfinite(e) ? e : 0.0;
}

std::size_t CoupledPianoCourse::activeModes(std::size_t s) const noexcept
{
    return s < p.stringCount ? modeCounts[s] : 0;
}

double CoupledPianoCourse::modalFrequencyHz(std::size_t s, std::size_t n) const noexcept
{
    return prepared && s < p.stringCount && n < modeCounts[s] ? frequencies[s][n] : 0.0;
}
} // namespace gameand::physics
