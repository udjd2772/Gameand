#pragma once

#include "CoupledOrthotropicPlateEigenmodes.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <complex>
#include <vector>

namespace gameand::physics
{
// Time-domain modal realization of the full coupled 2-D orthotropic plate.
// The eigenvectors come directly from the generalized K*phi=lambda*M*phi
// problem; the mass-normalized modal coordinates are advanced in FP64.
// This is the production time-domain realization of the full coupled plate.
class CoupledOrthotropicPlateSoundboard
{
public:
    struct BridgePort
    {
        double normalizedX = 0.5;
        double normalizedY = 0.5;
    };

    struct Parameters
    {
        double sampleRate = 48000.0;
        CoupledOrthotropicPlateEigenmodes::Parameters plate;
        // Structural loss factor plus Rayleigh damping C = alpha*M + beta*K.
        // The Rayleigh coefficients let low- and high-frequency plate modes
        // dissipate at physically distinct rates without changing FP64 state.
        double modalLossFactor = 0.025;
        double massProportionalDampingPerSecond = 0.0;
        double stiffnessProportionalDampingSeconds = 0.0;
        std::vector<BridgePort> bridgePorts;
        std::size_t radiationQuadratureX = 8;
        std::size_t radiationQuadratureY = 8;
        // Single far-field observation point for the baffled-plate monopole
        // approximation. Propagation delay is represented in sample history.
        double radiationObservationDistanceMetres = 1.0;
        double airDensityKgPerCubicMetre = 1.204;
        double speedOfSoundMetresPerSecond = 343.0;
    };

    bool prepare(const Parameters& parameters)
    {
        prepared = false;
        p = {};
        modes = {};
        bridgeShapes.clear();
        modalForces.clear();
        pendingBridgeForces.clear();
        lastSampleDiscretePortVelocity.clear();
        qPrevious.clear();
        qCurrent.clear();
        qNext.clear();
        radiationShapes.clear();
        radiationVolumeVelocityHistory.clear();

        if (!std::isfinite(parameters.sampleRate)
            || parameters.sampleRate < 22050.0 || parameters.sampleRate > 384000.0
            || !std::isfinite(parameters.modalLossFactor)
            || parameters.modalLossFactor < 0.0
            || parameters.modalLossFactor >= 1.0
            || !std::isfinite(parameters.massProportionalDampingPerSecond)
            || parameters.massProportionalDampingPerSecond < 0.0
            || !std::isfinite(parameters.stiffnessProportionalDampingSeconds)
            || parameters.stiffnessProportionalDampingSeconds < 0.0
            || parameters.bridgePorts.empty()
            || parameters.radiationQuadratureX == 0
            || parameters.radiationQuadratureY == 0
            || !std::isfinite(parameters.radiationObservationDistanceMetres)
            || parameters.radiationObservationDistanceMetres <= 0.0
            || parameters.radiationObservationDistanceMetres > 100.0
            || !std::isfinite(parameters.airDensityKgPerCubicMetre)
            || parameters.airDensityKgPerCubicMetre <= 0.0
            || !std::isfinite(parameters.speedOfSoundMetresPerSecond)
            || parameters.speedOfSoundMetresPerSecond <= 0.0)
            return false;
        for (const auto& port : parameters.bridgePorts)
            if (!validPoint(port.normalizedX, port.normalizedY))
                return false;

        CoupledOrthotropicPlateEigenmodes::Result solved;
        if (!CoupledOrthotropicPlateEigenmodes::solve(parameters.plate, solved))
            return false;

        // The offline eigensolve requests the configured mode budget, then the
        // time-domain realization retains only modes strictly below 0.45*fs.
        // Keep the eigenvectors mass-normalized; compact their row-major
        // [full DOF][mode] storage so every subsequent operator uses this
        // sample-rate-specific active basis.
        const auto requestedCount = parameters.plate.eigen.modeCount;
        if (requestedCount == 0
            || solved.frequenciesHz.size() != requestedCount
            || solved.eigenvaluesPerSecondSquared.size() != requestedCount
            || solved.fullDimension == 0
            || solved.fullEigenvectors.size() != solved.fullDimension * requestedCount)
            return false;
        const auto cutoffHz = parameters.sampleRate * 0.45;
        const auto activeEnd = std::lower_bound(
            solved.frequenciesHz.begin(), solved.frequenciesHz.end(), cutoffHz);
        const auto count = static_cast<std::size_t>(
            std::distance(solved.frequenciesHz.begin(), activeEnd));
        if (count == 0)
            return false;
        if (count < requestedCount)
        {
            std::vector<double> activeEigenvectors(solved.fullDimension * count);
            for (std::size_t dof = 0; dof < solved.fullDimension; ++dof)
                std::copy_n(solved.fullEigenvectors.data() + dof * requestedCount,
                    count, activeEigenvectors.data() + dof * count);
            solved.fullEigenvectors.swap(activeEigenvectors);
            solved.frequenciesHz.resize(count);
            solved.eigenvaluesPerSecondSquared.resize(count);
            solved.residualBounds.resize(count);
        }

        p = parameters;
        p.plate.eigen.modeCount = count;
        modes = std::move(solved);
        const auto portCount = p.bridgePorts.size();
        bridgeShapes.assign(portCount * count, 0.0);
        modalForces.assign(count, 0.0);
        pendingBridgeForces.assign(portCount, 0.0);
        lastSampleDiscretePortVelocity.assign(portCount, 0.0);
        qPrevious.assign(count, 0.0);
        qCurrent.assign(count, 0.0);
        qNext.assign(count, 0.0);
        radiationShapes.assign(count, 0.0);
        coefficients.resize(count);

        for (std::size_t port = 0; port < portCount; ++port)
            for (std::size_t mode = 0; mode < count; ++mode)
            {
                double shape = 0.0;
                if (!CoupledOrthotropicPlateEigenmodes::evaluateTransverseDisplacement(
                        p.plate, modes, mode,
                        p.bridgePorts[port].normalizedX,
                        p.bridgePorts[port].normalizedY, shape))
                    return false;
                bridgeShapes[port * count + mode] = shape;
            }

        // Midpoint area quadrature computes the spatially averaged normal
        // velocity used as the radiating-area source term.
        const auto nx = p.radiationQuadratureX;
        const auto ny = p.radiationQuadratureY;
        for (std::size_t iy = 0; iy < ny; ++iy)
            for (std::size_t ix = 0; ix < nx; ++ix)
            {
                const auto x = (static_cast<double>(ix) + 0.5)
                    / static_cast<double>(nx);
                const auto y = (static_cast<double>(iy) + 0.5)
                    / static_cast<double>(ny);
                for (std::size_t mode = 0; mode < count; ++mode)
                {
                    double shape = 0.0;
                    if (!CoupledOrthotropicPlateEigenmodes::evaluateTransverseDisplacement(
                            p.plate, modes, mode, x, y, shape))
                        return false;
                    radiationShapes[mode] += shape
                        / static_cast<double>(nx * ny);
                }
            }

        samplePeriod = 1.0 / p.sampleRate;
        radiationDelaySamples = p.radiationObservationDistanceMetres
            * p.sampleRate / p.speedOfSoundMetresPerSecond;
        radiationVolumeVelocityHistory.assign(
            static_cast<std::size_t>(std::ceil(radiationDelaySamples)) + 4, 0.0);
        radiationHistoryWriteIndex = 0;
        for (std::size_t mode = 0; mode < count; ++mode)
        {
            const auto omega = 2.0 * 3.1415926535897932384626433832795
                * modes.frequenciesHz[mode];
            const auto sigma = 0.5 * (p.modalLossFactor * omega
                + p.massProportionalDampingPerSecond
                + p.stiffnessProportionalDampingSeconds * omega * omega);
            // This recurrence uses the underdamped trigonometric form. Reject
            // non-physical/unsupported overdamped parameter combinations.
            if (!std::isfinite(sigma) || sigma >= omega)
                return false;
            const auto dampedSquared = std::max(0.0, omega * omega - sigma * sigma);
            const auto damped = std::sqrt(dampedSquared);
            const auto decay = std::exp(-sigma * samplePeriod);
            const auto angle = damped * samplePeriod;
            const auto cosine = std::cos(angle);
            const auto sineOverDamped = damped > omega * 1.0e-10
                ? std::sin(angle) / damped : samplePeriod;
            auto& c = coefficients[mode];
            c.omega = omega;
            c.sigma = sigma;
            c.radiusSquared = decay * decay;
            c.recurrence = 2.0 * decay * cosine;
            c.forceScale = (1.0 - decay
                * (cosine + sigma * sineOverDamped)) / (omega * omega);
            if (!std::isfinite(c.forceScale) || c.forceScale <= 0.0)
                return false;
        }
        // Precompute the exact force-to-midpoint-displacement map for the
        // next recurrence step. This is the discrete bridge compliance used
        // by a synchronized implicit string/board solve.
        bridgeMidpointCompliance.assign(portCount * portCount, 0.0);
        bridgeVelocityCompliance.assign(portCount * portCount, 0.0);
        for (std::size_t row = 0; row < portCount; ++row)
            for (std::size_t column = 0; column < portCount; ++column)
            {
                double compliance = 0.0;
                const auto* rowShape = bridgeShapes.data() + row * count;
                const auto* columnShape = bridgeShapes.data() + column * count;
                for (std::size_t mode = 0; mode < count; ++mode)
                    compliance += 0.5 * rowShape[mode]
                        * coefficients[mode].forceScale * columnShape[mode];
                bridgeMidpointCompliance[row * portCount + column] = compliance;

                double velocityCompliance = 0.0;
                for (std::size_t mode = 0; mode < count; ++mode)
                {
                    const auto radius = std::sqrt(coefficients[mode].radiusSquared);
                    if (!(radius > 0.0))
                        return false;
                    const auto cosine = coefficients[mode].recurrence / (2.0 * radius);
                    const auto sineSquared = 1.0 - cosine * cosine;
                    if (!(sineSquared > 0.0) || !std::isfinite(sineSquared))
                        return false;
                    const auto scale = 0.5 * coefficients[mode].omega
                        * coefficients[mode].omega / sineSquared;
                    const auto b = coefficients[mode].forceScale;
                    velocityCompliance += p.sampleRate * scale
                        * rowShape[mode] * columnShape[mode] * b * b;
                }
                bridgeVelocityCompliance[row * portCount + column] = velocityCompliance;
            }
        prepared = true;
        return true;
    }

    void reset() noexcept
    {
        std::fill(qPrevious.begin(), qPrevious.end(), 0.0);
        std::fill(qCurrent.begin(), qCurrent.end(), 0.0);
        std::fill(qNext.begin(), qNext.end(), 0.0);
        std::fill(modalForces.begin(), modalForces.end(), 0.0);
        std::fill(pendingBridgeForces.begin(), pendingBridgeForces.end(), 0.0);
        std::fill(lastSampleDiscretePortVelocity.begin(),
            lastSampleDiscretePortVelocity.end(), 0.0);
        lastRadiationVelocity = 0.0;
        lastRadiationVolumeVelocity = 0.0;
        lastRadiatedPressureValuePascals = 0.0;
        std::fill(radiationVolumeVelocityHistory.begin(),
            radiationVolumeVelocityHistory.end(), 0.0);
        radiationHistoryWriteIndex = 0;
    }

    bool addBridgeForce(std::size_t port, double forceNewtons) noexcept
    {
        if (!prepared || port >= p.bridgePorts.size()
            || !std::isfinite(forceNewtons))
            return false;
        const auto count = modalForces.size();
        const auto* shape = bridgeShapes.data() + port * count;
        for (std::size_t mode = 0; mode < count; ++mode)
            modalForces[mode] += forceNewtons * shape[mode];
        pendingBridgeForces[port] += forceNewtons;
        return true;
    }

    // Advances one sample with forces held constant over the sample interval.
    // Returns area-averaged normal surface velocity (m/s).
    double render() noexcept
    {
        if (!prepared)
            return 0.0;
        double radiationVelocity = 0.0;
        std::fill(lastSampleDiscretePortVelocity.begin(),
            lastSampleDiscretePortVelocity.end(), 0.0);

        // Evaluate the force-conjugate port velocity from the same affine
        // intercept and symmetric force-compliance map exposed to the
        // synchronized string/board solve. This makes the value consumed by
        // the discrete work ledger exactly consistent with that map, rather
        // than maintaining a second algebraically equivalent accumulation
        // path with a different floating-point summation order.
        for (std::size_t port = 0; port < p.bridgePorts.size(); ++port)
        {
            double offset = 0.0;
            for (std::size_t mode = 0; mode < qCurrent.size(); ++mode)
            {
                const auto& c = coefficients[mode];
                const auto freeNext = c.recurrence * qCurrent[mode]
                    - c.radiusSquared * qPrevious[mode];
                const auto radius = std::sqrt(c.radiusSquared);
                const auto cosine = c.recurrence / (2.0 * radius);
                const auto sineSquared = 1.0 - cosine * cosine;
                const auto energyScale = 0.5 * c.omega * c.omega / sineSquared;
                const auto phaseTerm = c.recurrence * qCurrent[mode]
                    - 2.0 * c.radiusSquared * qPrevious[mode];
                const auto shape = bridgeShapes[port * qCurrent.size() + mode];
                offset += p.sampleRate * energyScale * shape
                    * c.forceScale * phaseTerm;
                (void) freeNext;
            }
            lastSampleDiscretePortVelocity[port] = offset;
            for (std::size_t sourcePort = 0;
                 sourcePort < p.bridgePorts.size(); ++sourcePort)
                lastSampleDiscretePortVelocity[port] +=
                    bridgeVelocityCompliance[port * p.bridgePorts.size() + sourcePort]
                    * pendingBridgeForces[sourcePort];
        }

        for (std::size_t mode = 0; mode < qCurrent.size(); ++mode)
        {
            const auto& c = coefficients[mode];
            const auto freeNext = c.recurrence * qCurrent[mode]
                - c.radiusSquared * qPrevious[mode];
            const auto next = freeNext + c.forceScale * modalForces[mode];
            qNext[mode] = next;
            radiationVelocity += radiationShapes[mode]
                * (next - qCurrent[mode]) / samplePeriod;
        }
        qPrevious.swap(qCurrent);
        qCurrent.swap(qNext);
        std::fill(modalForces.begin(), modalForces.end(), 0.0);
        std::fill(pendingBridgeForces.begin(), pendingBridgeForces.end(), 0.0);
        lastRadiationVelocity = radiationVelocity;
        const auto plateArea = p.plate.lengthXMetres * p.plate.lengthYMetres;
        lastRadiationVolumeVelocity = plateArea * radiationVelocity;
        if (!radiationVolumeVelocityHistory.empty())
        {
            radiationVolumeVelocityHistory[radiationHistoryWriteIndex] =
                lastRadiationVolumeVelocity;
            const auto delayedVolumeVelocity = sampleRadiationHistory(
                radiationDelaySamples);
            const auto previousDelayedVolumeVelocity = sampleRadiationHistory(
                radiationDelaySamples + 1.0);
            // Far-field baffled-plate monopole: p = rho/(2*pi*r) * dQ/dt.
            // This is the emission-time pressure; propagation delay r/c is
            // applied by sampling the stored volume-velocity history above.
            lastRadiatedPressureValuePascals = p.airDensityKgPerCubicMetre
                / (2.0 * 3.1415926535897932384626433832795
                    * p.radiationObservationDistanceMetres)
                * (delayedVolumeVelocity - previousDelayedVolumeVelocity)
                * p.sampleRate;
            radiationHistoryWriteIndex = (radiationHistoryWriteIndex + 1)
                % radiationVolumeVelocityHistory.size();
        }
        return radiationVelocity;
    }

    double displacementAtBridgePort(std::size_t port) const noexcept
    {
        if (!prepared || port >= p.bridgePorts.size())
            return 0.0;
        double displacement = 0.0;
        const auto count = qCurrent.size();
        const auto* shape = bridgeShapes.data() + port * count;
        for (std::size_t mode = 0; mode < count; ++mode)
            displacement += shape[mode] * qCurrent[mode];
        return displacement;
    }

    // Backward-difference bridge velocity at the current sample boundary.
    // This kinematic observation is not the discrete force-conjugate velocity
    // required by a passive implicit string/board coupling.
    double velocityAtBridgePort(std::size_t port) const noexcept
    {
        if (!prepared || port >= p.bridgePorts.size())
            return 0.0;
        double velocity = 0.0;
        const auto count = qCurrent.size();
        const auto* shape = bridgeShapes.data() + port * count;
        for (std::size_t mode = 0; mode < count; ++mode)
            velocity += shape[mode] * (qCurrent[mode] - qPrevious[mode])
                / samplePeriod;
        return velocity;
    }

    // Exact affine midpoint displacement for the next sample:
    // q_mid(port) = offset(port) + sum_j C(port,j) * F_j.
    // The compliance is precomputed from the same FP64 recurrence used by
    // render(), so it is suitable for an implicit multi-port coupling solve.
    double midpointDisplacementOffsetForNextSampleAtBridgePort(
        std::size_t port) const noexcept
    {
        if (!prepared || port >= p.bridgePorts.size())
            return 0.0;
        double offset = 0.0;
        for (std::size_t mode = 0; mode < qCurrent.size(); ++mode)
        {
            const auto freeNext = coefficients[mode].recurrence * qCurrent[mode]
                - coefficients[mode].radiusSquared * qPrevious[mode];
            offset += bridgeShapes[port * qCurrent.size() + mode]
                * 0.5 * (qCurrent[mode] + freeNext);
        }
        return offset;
    }

    double midpointDisplacementComplianceAtBridgePorts(
        std::size_t rowPort, std::size_t columnPort) const noexcept
    {
        if (!prepared || rowPort >= p.bridgePorts.size()
            || columnPort >= p.bridgePorts.size())
            return 0.0;
        const auto count = p.bridgePorts.size();
        return bridgeMidpointCompliance[rowPort * count + columnPort];
    }

    // Exact discrete-gradient port velocity conjugate to the force held
    // over the most recently rendered sample. It is defined by
    // F_i * v_i * dt = the per-port share of the recurrence's exact input work.
    double discretePortVelocityAtBridgePort(std::size_t port) const noexcept
    {
        return prepared && port < lastSampleDiscretePortVelocity.size()
            ? lastSampleDiscretePortVelocity[port] : 0.0;
    }

    // Affine intercept for the next sample's force-conjugate port velocity.
    double discretePortVelocityOffsetForNextSampleAtBridgePort(
        std::size_t port) const noexcept
    {
        if (!prepared || port >= p.bridgePorts.size())
            return 0.0;
        double offset = 0.0;
        for (std::size_t mode = 0; mode < qCurrent.size(); ++mode)
        {
            const auto& c = coefficients[mode];
            const auto radius = std::sqrt(c.radiusSquared);
            const auto cosine = c.recurrence / (2.0 * radius);
            const auto sineSquared = 1.0 - cosine * cosine;
            const auto scale = 0.5 * c.omega * c.omega / sineSquared;
            const auto phase = c.recurrence * qCurrent[mode]
                - 2.0 * c.radiusSquared * qPrevious[mode];
            const auto shape = bridgeShapes[port * qCurrent.size() + mode];
            offset += p.sampleRate * scale * shape * c.forceScale * phase;
        }
        return offset;
    }

    // Predict the next sample's force-conjugate velocity at one port for
    // a complete simultaneous vector of bridge-port forces. This is the
    // direct affine interface for a synchronized multi-port string/board
    // solve: v_i = offset_i + sum_j C_ij F_j. No state is advanced.
    double predictDiscretePortVelocityAtBridgePort(
        std::size_t rowPort, const double* bridgeForcesNewtons,
        std::size_t forceCount) const noexcept
    {
        if (!prepared || rowPort >= p.bridgePorts.size()
            || bridgeForcesNewtons == nullptr
            || forceCount != p.bridgePorts.size())
            return 0.0;
        double velocity = discretePortVelocityOffsetForNextSampleAtBridgePort(rowPort);
        for (std::size_t columnPort = 0; columnPort < forceCount; ++columnPort)
        {
            if (!std::isfinite(bridgeForcesNewtons[columnPort]))
                return 0.0;
            velocity += discretePortVelocityComplianceAtBridgePorts(
                rowPort, columnPort) * bridgeForcesNewtons[columnPort];
        }
        return velocity;
    }

    double discretePortVelocityComplianceAtBridgePorts(
        std::size_t rowPort, std::size_t columnPort) const noexcept
    {
        if (!prepared || rowPort >= p.bridgePorts.size()
            || columnPort >= p.bridgePorts.size())
            return 0.0;
        const auto count = p.bridgePorts.size();
        return bridgeVelocityCompliance[rowPort * count + columnPort];
    }

    // Discrete storage associated with the damped recurrence. The
    // generalized eigenvectors are mass-normalized, so each modal mass is 1.
    // This quadratic form is the exact invariant of the unforced recurrence,
    // rather than a continuous-time q/qdot approximation.
    double modalDiscreteStorageEnergyJoules() const noexcept
    {
        if (!prepared)
            return 0.0;
        double energy = 0.0;
        for (std::size_t mode = 0; mode < qCurrent.size(); ++mode)
        {
            const auto& c = coefficients[mode];
            const auto radius = std::sqrt(c.radiusSquared);
            if (!(radius > 0.0) || !std::isfinite(radius))
                return 0.0;
            const auto cosine = c.recurrence / (2.0 * radius);
            const auto sineSquared = 1.0 - cosine * cosine;
            if (!(sineSquared > 0.0) || !std::isfinite(sineSquared))
                return 0.0;
            const auto current = qCurrent[mode];
            const auto previous = qPrevious[mode];
            const auto invariant = current * current
                + c.radiusSquared * previous * previous
                - c.recurrence * current * previous;
            const auto scale = 0.5 * c.omega * c.omega / sineSquared;
            energy += scale * invariant;
        }
        return std::isfinite(energy) && energy >= 0.0 ? energy : 0.0;
    }

    // Work delivered to the plate by a complete simultaneous bridge-force
    // vector over the next sample. This is computed from the force-conjugate
    // discrete port velocities, so it is exactly conjugate to the recurrence.
    double discreteInputWorkJoulesForNextSample(
        const double* bridgeForcesNewtons, std::size_t forceCount) const noexcept
    {
        if (!prepared || bridgeForcesNewtons == nullptr
            || forceCount != p.bridgePorts.size())
            return 0.0;
        double work = 0.0;
        for (std::size_t port = 0; port < forceCount; ++port)
        {
            const auto force = bridgeForcesNewtons[port];
            if (!std::isfinite(force))
                return 0.0;
            const auto velocity = predictDiscretePortVelocityAtBridgePort(
                port, bridgeForcesNewtons, forceCount);
            work += force * velocity * samplePeriod;
        }
        return std::isfinite(work) ? work : 0.0;
    }

    // Exact recurrence loss over the next unforced/forced update. For this
    // linear damped recurrence the dissipation is (1-r^2) times its current
    // discrete storage; the force contribution is accounted for separately
    // by discreteInputWorkJoulesForNextSample().
    double discreteDissipationJoulesForNextSample() const noexcept
    {
        if (!prepared)
            return 0.0;
        double dissipation = 0.0;
        for (std::size_t mode = 0; mode < qCurrent.size(); ++mode)
        {
            const auto& c = coefficients[mode];
            const auto radius = std::sqrt(c.radiusSquared);
            const auto cosine = c.recurrence / (2.0 * radius);
            const auto sineSquared = 1.0 - cosine * cosine;
            if (!(radius > 0.0) || !(sineSquared > 0.0)
                || !std::isfinite(sineSquared))
                return 0.0;
            const auto current = qCurrent[mode];
            const auto previous = qPrevious[mode];
            const auto invariant = current * current
                + c.radiusSquared * previous * previous
                - c.recurrence * current * previous;
            const auto scale = 0.5 * c.omega * c.omega / sineSquared;
            dissipation += scale * invariant * (1.0 - c.radiusSquared);
        }
        return std::isfinite(dissipation) && dissipation >= 0.0
            ? dissipation : 0.0;
    }

    double modalDecayRatePerSecond(std::size_t mode) const noexcept
    {
        return mode < coefficients.size() ? coefficients[mode].sigma : 0.0;
    }

    double modalT60Seconds(std::size_t mode) const noexcept
    {
        const auto sigma = modalDecayRatePerSecond(mode);
        return sigma > 0.0 ? std::log(1000.0) / sigma : 0.0;
    }

    struct Mobility
    {
        double conductanceSecondsPerKg = 0.0;
        double susceptanceSecondsPerKg = 0.0;
    };

    struct RadiationTransfer
    {
        double real = 0.0;
        double imag = 0.0;
    };

    double modeShapeAt(std::size_t mode, double normalizedX,
                       double normalizedY) const noexcept
    {
        if (!prepared || mode >= modes.frequenciesHz.size()
            || !validPoint(normalizedX, normalizedY))
            return 0.0;
        double shape = 0.0;
        return CoupledOrthotropicPlateEigenmodes::evaluateTransverseDisplacement(
            p.plate, modes, mode, normalizedX, normalizedY, shape) ? shape : 0.0;
    }

    double modalMassKg(std::size_t mode) const noexcept
    {
        return prepared && mode < modes.frequenciesHz.size() ? 1.0 : 0.0;
    }

    double modalLossFactor(std::size_t mode) const noexcept
    {
        if (!prepared || mode >= coefficients.size()
            || !(coefficients[mode].omega > 0.0))
            return 0.0;
        return 2.0 * coefficients[mode].sigma / coefficients[mode].omega;
    }

    Mobility mobilityAt(double normalizedX, double normalizedY,
                        double frequencyHz) const noexcept
    {
        Mobility result;
        if (!prepared || !validPoint(normalizedX, normalizedY)
            || !std::isfinite(frequencyHz) || frequencyHz <= 0.0)
            return result;
        const auto omega = 2.0 * 3.1415926535897932384626433832795 * frequencyHz;
        std::complex<double> mobility {};
        for (std::size_t mode = 0; mode < coefficients.size(); ++mode)
        {
            const auto shape = modeShapeAt(mode, normalizedX, normalizedY);
            const auto& c = coefficients[mode];
            const auto loss = modalLossFactor(mode);
            const auto denominator = std::complex<double>(
                c.omega * c.omega - omega * omega, loss * c.omega * omega);
            mobility += std::complex<double>(0.0, omega) * shape * shape
                / denominator;
        }
        result.conductanceSecondsPerKg = mobility.real();
        result.susceptanceSecondsPerKg = mobility.imag();
        return result;
    }

    RadiationTransfer radiationTransferForMode(std::size_t mode) const noexcept
    {
        if (!prepared || mode >= coefficients.size())
            return {};
        const auto omega = coefficients[mode].omega;
        const auto area = p.plate.lengthXMetres * p.plate.lengthYMetres;
        const auto phase = omega * p.radiationObservationDistanceMetres
            / p.speedOfSoundMetresPerSecond;
        const auto scale = p.airDensityKgPerCubicMetre * omega * area
            * radiationShapes[mode]
            / (2.0 * 3.1415926535897932384626433832795
                * p.radiationObservationDistanceMetres);
        return { scale * std::sin(phase), scale * std::cos(phase) };
    }

    double modalFrequency(std::size_t mode) const noexcept
    {
        return mode < modes.frequenciesHz.size() ? modes.frequenciesHz[mode] : 0.0;
    }

    std::size_t activeModeCount() const noexcept
    {
        return prepared ? modes.frequenciesHz.size() : 0;
    }

    double lastRadiationVelocityMetresPerSecond() const noexcept
    {
        return lastRadiationVelocity;
    }

    double lastRadiationVolumeVelocityCubicMetresPerSecond() const noexcept
    {
        return lastRadiationVolumeVelocity;
    }

    double lastRadiatedPressurePascals() const noexcept
    {
        return lastRadiatedPressureValuePascals;
    }

private:
    struct Recurrence
    {
        double omega = 0.0;
        double sigma = 0.0;
        double recurrence = 0.0;
        double radiusSquared = 0.0;
        double forceScale = 0.0;
    };

    double sampleRadiationHistory(double ageSamples) const noexcept
    {
        if (radiationVolumeVelocityHistory.empty()
            || !std::isfinite(ageSamples) || ageSamples < 0.0)
            return 0.0;
        const auto wholeAge = static_cast<std::size_t>(std::floor(ageSamples));
        const auto fraction = ageSamples - static_cast<double>(wholeAge);
        const auto size = radiationVolumeVelocityHistory.size();
        const auto index0 = (radiationHistoryWriteIndex + size
            - (wholeAge % size)) % size;
        const auto index1 = (index0 + size - 1) % size;
        return radiationVolumeVelocityHistory[index0] * (1.0 - fraction)
            + radiationVolumeVelocityHistory[index1] * fraction;
    }

    static bool validPoint(double x, double y) noexcept
    {
        return std::isfinite(x) && std::isfinite(y)
            && x >= 0.0 && x <= 1.0 && y >= 0.0 && y <= 1.0;
    }

    Parameters p;
    CoupledOrthotropicPlateEigenmodes::Result modes;
    std::vector<double> bridgeShapes;
    std::vector<double> bridgeMidpointCompliance;
    std::vector<double> bridgeVelocityCompliance;
    std::vector<double> modalForces;
    std::vector<double> pendingBridgeForces;
    std::vector<double> lastSampleDiscretePortVelocity;
    std::vector<double> qPrevious, qCurrent, qNext;
    std::vector<double> radiationShapes;
    std::vector<Recurrence> coefficients;
    double samplePeriod = 1.0 / 48000.0;
    double lastRadiationVelocity = 0.0;
    double lastRadiationVolumeVelocity = 0.0;
    double lastRadiatedPressureValuePascals = 0.0;
    double radiationDelaySamples = 0.0;
    std::vector<double> radiationVolumeVelocityHistory;
    std::size_t radiationHistoryWriteIndex = 0;
    bool prepared = false;
};
} // namespace gameand::physics
