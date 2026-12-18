#include "ModalPiano.h"
#include "OrthotropicPlateMaterial.h"

#include <algorithm>
#include <bit>
#include <cmath>
#include <complex>
#include <vector>

namespace gameand::physics
{
namespace
{
constexpr double pi = 3.1415926535897932384626433832795;
constexpr double twoPi = 2.0 * pi;

// Exact clamped-clamped Euler-Bernoulli beam roots (cosh(beta)cos(beta)=1)
// are cached once. A half-integer-pi approximation is insufficient for the
// first mode: it leaves a measurable non-zero edge slope.
double clampedBeamBeta(unsigned int mode) noexcept
{
    static const auto roots = []
    {
        std::array<double, 101> values {};
        for (unsigned int i = 1; i <= 100; ++i)
        {
            auto beta = (static_cast<double>(i) + 0.5) * pi;
            for (int iteration = 0; iteration < 24; ++iteration)
            {
                const auto ch = std::cosh(beta);
                const auto sh = std::sinh(beta);
                const auto cb = std::cos(beta);
                const auto sb = std::sin(beta);
                const auto derivative = sh * cb - ch * sb;
                if (std::abs(derivative) < 1.0e-300)
                    break;
                const auto step = (ch * cb - 1.0) / derivative;
                beta -= step;
                if (std::abs(step) < 1.0e-14)
                    break;
            }
            values[i] = beta;
        }
        return values;
    }();
    return mode > 0 && mode < roots.size()
        ? roots[mode] : (static_cast<double>(mode) + 0.5) * pi;
}

// Clamped-clamped Euler-Bernoulli beam functions form a separable product
// basis for this diagonal modal approximation. The product functions enforce
// zero displacement and slope at all four edges, but the implementation does
// not solve the full coupled 2-D orthotropic Ritz eigenproblem: cross-bending
// terms can couple distinct product functions and are omitted off-diagonal.
double clampedBeamShapeRaw(unsigned int mode, double x) noexcept
{
    const auto beta = clampedBeamBeta(mode);
    const auto expBeta = std::exp(beta);
    const auto expMinusBeta = std::exp(-beta);
    const auto denominator = 0.5 * (expBeta - expMinusBeta) - std::sin(beta);
    const auto delta = (-expMinusBeta + std::cos(beta) - std::sin(beta)) / denominator;
    const auto bx = beta * x;
    return 0.5 * (delta * std::exp(bx) + (2.0 - delta) * std::exp(-bx))
         - std::cos(bx) + (1.0 - delta) * std::sin(bx);
}

double clampedBeamShapeScale(unsigned int mode) noexcept
{
    double peak = 0.0;
    constexpr int intervals = 1024;
    for (int i = 0; i <= intervals; ++i)
        peak = std::max(peak, std::abs(clampedBeamShapeRaw(
            mode, static_cast<double>(i) / static_cast<double>(intervals))));
    return peak > 0.0 ? 1.0 / peak : 1.0;
}

double clampedBeamShapeNorm(unsigned int mode, double scale, double length) noexcept
{
    constexpr int intervals = 1024;
    double sum = 0.0;
    for (int i = 0; i <= intervals; ++i)
    {
        const auto x = static_cast<double>(i) / static_cast<double>(intervals);
        const auto value = clampedBeamShapeRaw(mode, x) * scale;
        sum += (i == 0 || i == intervals ? 0.5 : 1.0) * value * value;
    }
    return length * sum / static_cast<double>(intervals);
}

double clampedBeamShape(unsigned int mode, double x, double scale) noexcept
{
    return clampedBeamShapeRaw(mode, std::clamp(x, 0.0, 1.0)) * scale;
}
}

bool ModalString::prepare(const Parameters& parameters) noexcept
{
    prepared = false;
    const auto finite = [](double x) { return std::isfinite(x); };
    if (!finite(parameters.sampleRate) || parameters.sampleRate < 22050.0
        || parameters.sampleRate > 384000.0
        || !finite(parameters.lengthMetres) || parameters.lengthMetres <= 0.05
        || !finite(parameters.fundamentalHz) || parameters.fundamentalHz <= 10.0
        || parameters.fundamentalHz >= parameters.sampleRate * 0.45
        || !finite(parameters.inharmonicity) || parameters.inharmonicity < 0.0
        || parameters.inharmonicity > 0.02
        || !finite(parameters.tensionNewtons) || parameters.tensionNewtons <= 0.0
        || !finite(parameters.axialRigidityNewtons) || parameters.axialRigidityNewtons < 0.0
        || !finite(parameters.linearDensityKgPerMetre) || parameters.linearDensityKgPerMetre <= 0.0
        || !finite(parameters.hammerMassKg) || parameters.hammerMassKg <= 0.0
        || !finite(parameters.strikePosition) || parameters.strikePosition <= 0.0
        || parameters.strikePosition >= 1.0
        || !finite(parameters.hammerWidthMetres) || parameters.hammerWidthMetres <= 0.0
        || !finite(parameters.feltStiffnessNPerM15) || parameters.feltStiffnessNPerM15 <= 0.0
        || !finite(parameters.feltDampingNsPerM15) || parameters.feltDampingNsPerM15 < 0.0
        || !finite(parameters.sigma0PerSecond) || parameters.sigma0PerSecond < 0.0
        || !finite(parameters.sigma1Seconds) || parameters.sigma1Seconds < 0.0
        || !finite(parameters.damperLossPerSecond) || parameters.damperLossPerSecond < 0.0)
        return false;

    p = parameters;
    const auto modalMass = p.linearDensityKgPerMetre * p.lengthMetres * 0.5;
    const auto x = p.strikePosition * p.lengthMetres;
    const auto ei = p.inharmonicity * p.tensionNewtons * p.lengthMetres * p.lengthMetres
                  / (pi * pi);

    for (std::size_t i = 0; i < modeCount; ++i)
    {
        auto& mode = modes[i];
        const auto n = static_cast<double>(i + 1);
        const auto n2 = n * n;
        const auto omega = twoPi * p.fundamentalHz * n
                         * std::sqrt((1.0 + p.inharmonicity * n2)
                                    / (1.0 + p.inharmonicity));
        mode.frequency = omega / twoPi;
        mode.omega = omega;
        mode.internalSigma = p.sigma0PerSecond + p.sigma1Seconds * omega * omega;
        mode.damperSigma = p.damperLossPerSecond;
        mode.previous = mode.current = 0.0;
        mode.modalMass = modalMass;

        const auto k = n * pi / p.lengthMetres;
        mode.waveNumberSquared = k * k;
        const auto shapeAtStrike = std::sin(k * x);
        const auto spatialAperture = std::exp(-0.5 * k * k
            * p.hammerWidthMetres * p.hammerWidthMetres);
        // Do not let modes above the audio Nyquist region fold back as metallic
        // aliases. Their contribution is physically unresolved at this rate.
        if (mode.frequency >= p.sampleRate * 0.45)
        {
            mode.strikeShape = 0.0;
            mode.bridgeForcePerMetre = 0.0;
        }
        else
        {
            mode.strikeShape = shapeAtStrike * spatialAperture;
            const auto sign = (static_cast<int>(i) % 2 == 0) ? -1.0 : 1.0;
            mode.bridgeForcePerMetre = sign * (p.tensionNewtons * k + ei * k * k * k);
        }
    }

    damperPedal = 0.0;
    updateModeDamping();
    reset();
    prepared = true;
    return true;
}

void ModalString::updateModeDamping() noexcept
{
    for (auto& mode : modes)
    {
        const auto sigma = mode.internalSigma
            + mode.damperSigma * (1.0 - damperPedal);
        const auto dampedOmega = std::sqrt(std::max(0.0,
            mode.omega * mode.omega - sigma * sigma));
        const auto radius = std::exp(-sigma / p.sampleRate);
        mode.recurrence = 2.0 * radius * std::cos(dampedOmega / p.sampleRate);
        mode.radiusSquared = radius * radius;
    }
}

bool ModalString::setDamperPedalPosition(double normalizedPosition) noexcept
{
    if (!prepared || !std::isfinite(normalizedPosition)
        || normalizedPosition < 0.0 || normalizedPosition > 1.0)
        return false;
    if (normalizedPosition != damperPedal)
    {
        damperPedal = normalizedPosition;
        updateModeDamping();
    }
    return true;
}

void ModalString::reset() noexcept
{
    for (auto& mode : modes)
        mode.previous = mode.current = 0.0;
    hammerDisplacement = 0.0;
    hammerVelocity = 0.0;
    maximumCompression = 0.0;
    geometricTensionIncrement = 0.0;
    contactSamples = 0;
    damperPedal = 0.0;
    updateModeDamping();
    hammerActive = false;
}

void ModalString::strike(double velocityMetresPerSecond) noexcept
{
    if (!prepared || !std::isfinite(velocityMetresPerSecond)
        || velocityMetresPerSecond <= 0.0)
        return;

    for (auto& mode : modes)
        mode.previous = mode.current = 0.0;
    hammerDisplacement = 0.0;
    hammerVelocity = std::clamp(velocityMetresPerSecond, 0.01, 8.0);
    maximumCompression = 0.0;
    contactSamples = 0;
    hammerActive = true;
}

double ModalString::renderBridgeForce() noexcept
{
    if (!prepared)
        return 0.0;

    const auto dt = 1.0 / p.sampleRate;
    const auto dt2 = dt * dt;
    double displacementAtStrike = 0.0;
    double velocityAtStrike = 0.0;
    for (const auto& mode : modes)
    {
        displacementAtStrike += mode.current * mode.strikeShape;
        velocityAtStrike += (mode.current - mode.previous) * mode.strikeShape / dt;
    }

    double contactForce = 0.0;
    if (hammerActive)
    {
        const auto predictedHammerPosition = hammerDisplacement + hammerVelocity * dt;
        const auto compression = predictedHammerPosition - displacementAtStrike;
        if (compression > 0.0)
        {
            maximumCompression = std::max(maximumCompression, compression);
            // Solve the nonlinear felt law against the hammer/string
            // effective mass instead of evaluating force from an unconstrained
            // predicted overlap. The same sample-held force updates hammer
            // and string modal coordinates, enforcing equal-and-opposite
            // contact impulse in the discrete step.
            double inverseEffectiveMass = 1.0 / p.hammerMassKg;
            for (const auto& mode : modes)
                inverseEffectiveMass += mode.strikeShape * mode.strikeShape
                    / mode.modalMass;
            const auto freeRelativeVelocity = hammerVelocity - velocityAtStrike;
            const auto freeCompression = compression;
            const auto maximumForce = freeCompression
                / (dt2 * inverseEffectiveMass);
            const auto contactLaw = [&](double force)
            {
                const auto correctedCompression = std::max(0.0,
                    freeCompression - force * dt2 * inverseEffectiveMass);
                const auto correctedRelativeVelocity = freeRelativeVelocity
                    - force * dt * inverseEffectiveMass;
                const auto root = std::sqrt(correctedCompression);
                return p.feltStiffnessNPerM15 * correctedCompression * root
                    + p.feltDampingNsPerM15 * root * correctedRelativeVelocity;
            };
            double lowerForce = 0.0;
            double upperForce = maximumForce;
            for (int iteration = 0; iteration < 32; ++iteration)
            {
                const auto candidate = 0.5 * (lowerForce + upperForce);
                if (candidate - contactLaw(candidate) > 0.0)
                    upperForce = candidate;
                else
                    lowerForce = candidate;
            }
            contactForce = 0.5 * (lowerForce + upperForce);
            hammerVelocity -= contactForce * dt / p.hammerMassKg;
            hammerDisplacement = predictedHammerPosition
                - contactForce * dt2 / p.hammerMassKg;
            ++contactSamples;
        }
        else
        {
            hammerDisplacement = predictedHammerPosition;
            hammerActive = false;
            hammerVelocity = 0.0;
        }
    }

    // Mid-plane stretching couples all transverse modes through one
    // instantaneous axial-tension increment. For sine modes,
    // integral(w_x^2 dx) = L/2 * sum(k_n^2 q_n^2), hence
    // deltaT = EA/4 * sum(k_n^2 q_n^2).
    double modalSlopeEnergy = 0.0;
    for (const auto& mode : modes)
        modalSlopeEnergy += mode.waveNumberSquared * mode.current * mode.current;
    geometricTensionIncrement = 0.25 * p.axialRigidityNewtons * modalSlopeEnergy;

    double bridgeForce = 0.0;
    for (auto& mode : modes)
    {
        const auto contactAcceleration = contactForce * mode.strikeShape / mode.modalMass;
        const auto stretchingAcceleration = -geometricTensionIncrement
            * mode.waveNumberSquared * mode.current / p.linearDensityKgPerMetre;
        const auto modalAcceleration = contactAcceleration + stretchingAcceleration;
        const auto next = mode.recurrence * mode.current
                        - mode.radiusSquared * mode.previous
                        + modalAcceleration * dt2;
        mode.previous = mode.current;
        mode.current = next;
        bridgeForce += mode.bridgeForcePerMetre * mode.current;
    }
    return std::isfinite(bridgeForce) ? bridgeForce : 0.0;
}

double ModalString::modalFrequency(std::size_t index) const noexcept
{
    return index < modeCount ? modes[index].frequency : 0.0;
}

bool Soundboard::prepare(double newSampleRate) noexcept
{
    prepared = false;
    activeModes = 0;
    if (!std::isfinite(newSampleRate) || newSampleRate < 22050.0 || newSampleRate > 384000.0)
        return false;

    try
    {
        if (!storage)
            storage = std::make_unique<Storage>();
    }
    catch (...)
    {
        return false;
    }

    // Research-informed diagonal product approximation for a large grand
    // soundboard. Its scalar frequencies use the clamped orthotropic plate
    // dispersion form discussed by Boutillon & Ege (2013), with modal-density
    // context from Ege et al. (2013). This is not a geometry-resolved FEM or
    // the full coupled 2-D Ritz eigenproblem; see the formulation audit.
    // It is not a fitted Steinway-specific board.
    constexpr double length = 1.70;
    constexpr double width = 1.30;
    constexpr double arealMass = 7.0;          // kg/m^2, board plus ribs
    constexpr double rigidityX = 3825.0;       // N m
    constexpr double rigidityY = 1700.0;       // N m
    // Orthotropic spruce does not satisfy the elliptic/isotropic closure
    // Dxy = sqrt(D11 * D22). Boutillon & Ege (2013), Table 1, report
    // Norway-spruce EL=15.8 GPa, ER=0.85 GPa, GLR=0.84 GPa and nuLR=0.3.
    // Applying their Kirchhoff-plate constitutive relation gives
    // gamma = Dxy/sqrt(D11*D22) ~= 0.52579 for the bare panel.
    // The present D11/D22 are still provisional homogenized board values;
    // this material-derived ratio is therefore an explicit first-order prior,
    // not a fit to a particular ribbed piano soundboard.
    // Compute the dimensionless Kirchhoff mixed-bending coefficient from
    // the reciprocal orthotropic plane-stress constants. The nominal panel
    // thickness cancels from this ratio; the directional board rigidities
    // below remain separate provisional homogenized inputs.
    const OrthotropicPlateMaterial spruceMaterial {
        15.8e9, 0.85e9, 0.84e9, 0.3, 0.01
    };
    OrthotropicPlateBendingRigidity spruceBending {};
    if (!spruceMaterial.calculateBendingRigidity(spruceBending))
        return false;
    const auto spruceOrthotropyCouplingRatio =
        spruceBending.kirchhoffMixedCouplingRatio;
    const auto rigidityCross = spruceOrthotropyCouplingRatio
        * std::sqrt(rigidityX * rigidityY);
    const auto maximumFrequency = std::min(20000.0, 0.45 * newSampleRate);
    constexpr double microphoneX = 0.85;
    constexpr double microphoneY = 0.65;
    constexpr double microphoneHeight = 1.50;
    constexpr double airDensity = 1.20;
    constexpr double soundSpeed = 343.0;
    constexpr double piLocal = 3.1415926535897932384626433832795;
    constexpr double twoPiLocal = 2.0 * piLocal;
    constexpr double radiationGridStep = 0.015;
    std::array<double, 101> shapeScaleX {};
    std::array<double, 101> shapeScaleY {};
    std::array<double, 101> shapeNormX {};
    std::array<double, 101> shapeNormY {};
    for (unsigned int i = 1; i <= 100; ++i)
    {
        shapeScaleX[i] = clampedBeamShapeScale(i);
        shapeScaleY[i] = clampedBeamShapeScale(i);
        shapeNormX[i] = clampedBeamShapeNorm(i, shapeScaleX[i], length);
        shapeNormY[i] = clampedBeamShapeNorm(i, shapeScaleY[i], width);
    }

    storage->modes.fill(Mode {});
    for (auto& zone : storage->bridgeZoneShapesByZone)
        zone.fill(0.0);
    storage->recurrence.fill(0.0);
    storage->radiusSquared.fill(0.0);
    storage->previous.fill(0.0);
    storage->current.fill(0.0);
    storage->forceToDisplacementScale.fill(0.0);
    storage->radiationVelocityScale.fill(0.0);
    storage->radiationDisplacementScale.fill(0.0);
    pendingZoneForces.fill(0.0);
    bridgeZoneDisplacement.fill(0.0);
    bridgeZoneVelocity.fill(0.0);
    lastSampleDiscretePortVelocity.fill(0.0);
    lastSampleDiscretePortVelocityOffset.fill(0.0);
    requestedBridgePortMask = 0;
    requestedDiscreteAffinePortMask = 0;
    projectedBridgePortMask = 0;
    pendingBridgeForceMask = 0;
    activeModes = 0;
    // The orthotropic diagonal approximation changes the density of candidate
    // frequencies below the audio ceiling. Do not fail preparation merely
    // because more than modeCount candidate modes lie below that ceiling:
    // collect candidates, sort by physical frequency, then retain the lowest
    // modeCount. This preserves the configured modal-state budget while
    // avoiding the previous enumeration-order truncation/failure.
    std::vector<Mode> candidates;
    try
    {
        candidates.reserve(4096);
        for (unsigned int m = 1; m <= 100; ++m)
        {
            for (unsigned int n = 1; n <= 100; ++n)
            {
                const auto mp = clampedBeamBeta(m) / piLocal;
                const auto np = clampedBeamBeta(n) / piLocal;
                const auto mx = mp / length;
                const auto ny = np / width;
                const auto omega = piLocal * piLocal / std::sqrt(arealMass)
                    * std::sqrt(rigidityX * mx * mx * mx * mx
                        + 2.0 * rigidityCross * mx * mx * ny * ny
                        + rigidityY * ny * ny * ny * ny);
                const auto frequency = omega / twoPiLocal;
                if (frequency >= maximumFrequency)
                    continue;

                Mode mode {};
                mode.frequency = frequency;
                mode.angularFrequency = omega;
                mode.bridgeModeX = m;
                mode.bridgeModeY = n;
                mode.shapeScaleX = shapeScaleX[m];
                mode.shapeScaleY = shapeScaleY[n];
                // Modal mass is the integral of the squared, peak-normalized
                // separable mode shape over the physical board surface.
                mode.modalMass = arealMass * shapeNormX[m] * shapeNormY[n];
                mode.lossFactor = 0.0;
                mode.radiationWeightReal = 0.0;
                mode.radiationWeightImag = 0.0;
                candidates.push_back(mode);
            }
        }
    }
    catch (...)
    {
        return false;
    }
    if (candidates.empty())
        return false;

    std::sort(candidates.begin(), candidates.end(),
        [](const Mode& a, const Mode& b) { return a.frequency < b.frequency; });
    activeModes = std::min(modeCount, candidates.size());
    std::copy_n(candidates.begin(), activeModes, storage->modes.begin());

    // Suzuki (1986), p. 1576: first Steinway Model L board mode loss factor
    // 0.064; higher modes approximately 0.02-0.03. Use 0.025 as a provisional
    // empirical prior for higher modes, not as a fit to this generic board.
    // The reference board included a rim and brace; this damping prior alone does not add either structure.
    for (std::size_t i = 0; i < activeModes; ++i)
    {
        auto& mode = storage->modes[i];
        mode.lossFactor = (i == 0) ? 0.064 : 0.025;
        const auto sigma = 0.5 * mode.lossFactor * mode.angularFrequency;
        const auto dampedOmega = std::sqrt(std::max(0.0,
            mode.angularFrequency * mode.angularFrequency - sigma * sigma));
        const auto radius = std::exp(-sigma / newSampleRate);
        storage->recurrence[i] = 2.0 * radius * std::cos(dampedOmega / newSampleRate);
        storage->radiusSquared[i] = radius * radius;
        storage->forceToDisplacementScale[i] = 1.0
            / (mode.modalMass * newSampleRate * newSampleRate);
    }

    // Precompute a small set of spatial bridge drive zones. The audio thread
    // accumulates forces by zone; it never loops over every mode per voice.
    for (std::size_t i = 0; i < activeModes; ++i)
    {
        const auto& mode = storage->modes[i];
        for (std::size_t zone = 0; zone < bridgeZoneCount; ++zone)
        {
            const auto keyPosition = (static_cast<double>(zone) + 0.5)
                                   / static_cast<double>(bridgeZoneCount);
            const auto bridgeX = (0.10 + 0.80 * keyPosition) * length;
            const auto bridgeY = 0.12 * width;
            const auto shape =
                clampedBeamShape(mode.bridgeModeX, bridgeX / length, mode.shapeScaleX)
              * clampedBeamShape(mode.bridgeModeY, bridgeY / width, mode.shapeScaleY);
            storage->bridgeZoneShapesByZone[zone][i] = shape;
        }
    }

    // The exact recurrence work gives a force-conjugate velocity affine map.
    // Its force Jacobian is a symmetric positive-semidefinite Gram matrix:
    // C[z,j] = sampleRate * sum_i(E_i * g_i^2 * phi[z,i] * phi[j,i]).
    // Build it once in prepare(), not in the audio callback. E_i is the
    // recurrence storage scale and g_i maps modal force to displacement.
    for (auto& row : discretePortVelocityCompliance)
        row.fill(0.0);
    for (auto& row : midpointDisplacementCompliance)
        row.fill(0.0);
    discretePortVelocityOffsetScale.fill(0.0);
    for (std::size_t i = 0; i < activeModes; ++i)
    {
        const auto radius = std::sqrt(storage->radiusSquared[i]);
        if (!(radius > 0.0) || !std::isfinite(radius))
            continue;
        const auto cosine = storage->recurrence[i] / (2.0 * radius);
        const auto sineSquared = 1.0 - cosine * cosine;
        if (!(sineSquared > 0.0) || !std::isfinite(sineSquared))
            continue;
        const auto energyScale = 0.5 * storage->modes[i].modalMass
            * storage->modes[i].angularFrequency
            * storage->modes[i].angularFrequency / sineSquared;
        const auto forceScale = storage->forceToDisplacementScale[i];
        discretePortVelocityOffsetScale[i] =
            newSampleRate * energyScale * forceScale;
        const auto velocityWeight = newSampleRate * energyScale
            * forceScale * forceScale;
        const auto displacementWeight = 0.5 * forceScale;
        for (std::size_t row = 0; row < bridgeZoneCount; ++row)
        {
            const auto rowShape = storage->bridgeZoneShapesByZone[row][i];
            for (std::size_t column = row; column < bridgeZoneCount; ++column)
            {
                const auto product = rowShape
                    * storage->bridgeZoneShapesByZone[column][i];
                discretePortVelocityCompliance[row][column] +=
                    velocityWeight * product;
                midpointDisplacementCompliance[row][column] +=
                    displacementWeight * product;
            }
        }
    }
    for (std::size_t row = 0; row < bridgeZoneCount; ++row)
        for (std::size_t column = row + 1; column < bridgeZoneCount; ++column)
        {
            discretePortVelocityCompliance[column][row] =
                discretePortVelocityCompliance[row][column];
            midpointDisplacementCompliance[column][row] =
                midpointDisplacementCompliance[row][column];
        }
    lastSampleDiscretePortVelocityOffset.fill(0.0);

    // Precompute the baffled-front-face Rayleigh-integral transfer from each
    // mode to a 1.5 m reference microphone. The receiver is in the front
    // half-space: rear-face radiation is not a second delayed negative source
    // at an invented depth. The baffle boundary condition excludes it here.
    const auto baseGridX = static_cast<std::size_t>(std::ceil(length / radiationGridStep));
    const auto baseGridY = static_cast<std::size_t>(std::ceil(width / radiationGridStep));
    std::vector<double> shapeX, shapeY, xDistanceSquared, yDistanceSquared;
    for (std::size_t modeIndex = 0; modeIndex < activeModes; ++modeIndex)
    {
        const auto& mode = storage->modes[modeIndex];
        const auto waveNumber = mode.angularFrequency / soundSpeed;
        // Resolve both the structural mode shape and the outgoing acoustic
        // phase. Eight points per structural half-wave alone are insufficient:
        // at high audio frequencies the Rayleigh kernel oscillates faster than
        // the plate eigenfunction. Since r >= microphoneHeight, these direction
        // cosine bounds conservatively limit the phase step to pi/4.
        const auto maxDirectionX = std::max(microphoneX, length - microphoneX)
                                 / microphoneHeight;
        const auto maxDirectionY = std::max(microphoneY, width - microphoneY)
                                 / microphoneHeight;
        const auto minimumPhaseGridX = static_cast<std::size_t>(std::ceil(
            4.0 * waveNumber * maxDirectionX * length / piLocal));
        const auto minimumPhaseGridY = static_cast<std::size_t>(std::ceil(
            4.0 * waveNumber * maxDirectionY * width / piLocal));
        const auto gridX = std::max({baseGridX,
            static_cast<std::size_t>(8U * mode.bridgeModeX), minimumPhaseGridX});
        const auto gridY = std::max({baseGridY,
            static_cast<std::size_t>(8U * mode.bridgeModeY), minimumPhaseGridY});
        const auto gridStepX = length / static_cast<double>(gridX);
        const auto gridStepY = width / static_cast<double>(gridY);
        shapeX.resize(gridX);
        shapeY.resize(gridY);
        xDistanceSquared.resize(gridX);
        yDistanceSquared.resize(gridY);

        for (std::size_t ix = 0; ix < gridX; ++ix)
        {
            const auto x = (static_cast<double>(ix) + 0.5) * gridStepX;
            shapeX[ix] = clampedBeamShape(mode.bridgeModeX, x / length, mode.shapeScaleX);
            xDistanceSquared[ix] = (x - microphoneX) * (x - microphoneX);
        }
        for (std::size_t iy = 0; iy < gridY; ++iy)
        {
            const auto y = (static_cast<double>(iy) + 0.5) * gridStepY;
            shapeY[iy] = clampedBeamShape(mode.bridgeModeY, y / width, mode.shapeScaleY);
            yDistanceSquared[iy] = (y - microphoneY) * (y - microphoneY);
        }

        std::complex<double> integral {};
        const auto dArea = gridStepX * gridStepY;
        for (std::size_t iy = 0; iy < gridY; ++iy)
        {
            const auto y2 = yDistanceSquared[iy];
            const auto sy = shapeY[iy];
            for (std::size_t ix = 0; ix < gridX; ++ix)
            {
                const auto phi = shapeX[ix] * sy;
                if (std::abs(phi) < 1.0e-12)
                    continue;
                const auto x2 = xDistanceSquared[ix];
                const auto rf = std::sqrt(x2 + y2 + microphoneHeight * microphoneHeight);
                const auto frontPhase = waveNumber * rf;
                const std::complex<double> front(std::cos(frontPhase), -std::sin(frontPhase));
                integral += phi * dArea * front / rf;
            }
        }
        const std::complex<double> radiationFactor(0.0,
            mode.angularFrequency * airDensity / (2.0 * piLocal));
        const auto weight = radiationFactor * integral;
        storage->modes[modeIndex].radiationWeightReal = weight.real();
        storage->modes[modeIndex].radiationWeightImag = weight.imag();
        storage->radiationVelocityScale[modeIndex] = weight.real() * (0.5 * newSampleRate);
        storage->radiationDisplacementScale[modeIndex] = -weight.imag() * mode.angularFrequency;
    }

    sampleRate = newSampleRate;
    pendingZoneForces.fill(0.0);
    requestedBridgePortMask = 0;
    requestedDiscreteAffinePortMask = 0;
    projectedBridgePortMask = 0;
    pendingBridgeForceMask = 0;
    modalDiscreteInputWorkJoules = 0.0;
    modalDiscreteInputWorkByBridgeZoneJoules.fill(0.0);
    lastSampleInputWorkByBridgeZoneJoules.fill(0.0);
    lastSampleBridgeForceByZoneNewtons.fill(0.0);
    lastSampleDiscretePortVelocity.fill(0.0);
    lastSampleDiscretePortVelocityOffset.fill(0.0);
    nextSampleDiscretePortVelocityOffset.fill(0.0);
    nextSampleMidpointDisplacementOffset.fill(0.0);
    modalDiscreteDissipationJoules = 0.0;
    prepared = true;
    return true;
}

void Soundboard::setDiscreteEnergyLedgerEnabled(bool enabled) noexcept
{
    discreteEnergyLedgerEnabled = enabled;
    modalDiscreteInputWorkJoules = 0.0;
    modalDiscreteInputWorkByBridgeZoneJoules.fill(0.0);
    lastSampleInputWorkByBridgeZoneJoules.fill(0.0);
    lastSampleBridgeForceByZoneNewtons.fill(0.0);
    lastSampleDiscretePortVelocity.fill(0.0);
    lastSampleDiscretePortVelocityOffset.fill(0.0);
    nextSampleDiscretePortVelocityOffset.fill(0.0);
    nextSampleMidpointDisplacementOffset.fill(0.0);
    modalDiscreteDissipationJoules = 0.0;
}

void Soundboard::requestDiscretePortAffineMapAtBridgeZone(std::size_t zone) const noexcept
{
    if (zone >= bridgeZoneCount || !prepared)
        return;
    const auto bit = static_cast<std::uint8_t>(1U << static_cast<unsigned int>(zone));
    requestedBridgePortMask = static_cast<std::uint8_t>(requestedBridgePortMask | bit);
    requestedDiscreteAffinePortMask = static_cast<std::uint8_t>(
        requestedDiscreteAffinePortMask | bit);
}

void Soundboard::reset() noexcept
{
    if (storage)
    {
        storage->previous.fill(0.0);
        storage->current.fill(0.0);
    }
    pendingZoneForces.fill(0.0);
    bridgeZoneDisplacement.fill(0.0);
    bridgeZoneVelocity.fill(0.0);
    requestedBridgePortMask = 0;
    projectedBridgePortMask = 0;
    pendingBridgeForceMask = 0;
    modalDiscreteInputWorkJoules = 0.0;
    modalDiscreteInputWorkByBridgeZoneJoules.fill(0.0);
    lastSampleInputWorkByBridgeZoneJoules.fill(0.0);
    lastSampleBridgeForceByZoneNewtons.fill(0.0);
    lastSampleDiscretePortVelocity.fill(0.0);
    lastSampleDiscretePortVelocityOffset.fill(0.0);
    nextSampleDiscretePortVelocityOffset.fill(0.0);
    nextSampleMidpointDisplacementOffset.fill(0.0);
    modalDiscreteDissipationJoules = 0.0;
}

void Soundboard::addBridgeForce(double bridgeForceNewtons,
                                double normalizedKeyPosition) noexcept
{
    if (!prepared || !std::isfinite(bridgeForceNewtons)
        || !std::isfinite(normalizedKeyPosition))
        return;

    const auto keyPosition = std::clamp(normalizedKeyPosition, 0.0, 1.0);
    const auto zone = std::min(bridgeZoneCount - 1,
        static_cast<std::size_t>(keyPosition * static_cast<double>(bridgeZoneCount)));
    pendingZoneForces[zone] += bridgeForceNewtons;
    pendingBridgeForceMask = static_cast<std::uint8_t>(pendingBridgeForceMask
        | static_cast<std::uint8_t>(1U << static_cast<unsigned int>(zone)));
}

double Soundboard::bridgeDisplacementAt(double normalizedKeyPosition) const noexcept
{
    if (!prepared || !std::isfinite(normalizedKeyPosition))
        return 0.0;
    const auto position = std::clamp(normalizedKeyPosition, 0.0, 1.0);
    const auto zone = std::min(bridgeZoneCount - 1,
        static_cast<std::size_t>(position * static_cast<double>(bridgeZoneCount)));
    requestedBridgePortMask = static_cast<std::uint8_t>(requestedBridgePortMask
        | static_cast<std::uint8_t>(1U << static_cast<unsigned int>(zone)));
    return bridgeZoneDisplacement[zone];
}

double Soundboard::bridgeVelocityAt(double normalizedKeyPosition) const noexcept
{
    if (!prepared || !std::isfinite(normalizedKeyPosition))
        return 0.0;
    const auto position = std::clamp(normalizedKeyPosition, 0.0, 1.0);
    const auto zone = std::min(bridgeZoneCount - 1,
        static_cast<std::size_t>(position * static_cast<double>(bridgeZoneCount)));
    requestedBridgePortMask = static_cast<std::uint8_t>(requestedBridgePortMask
        | static_cast<std::uint8_t>(1U << static_cast<unsigned int>(zone)));
    return bridgeZoneVelocity[zone];
}

double Soundboard::render() noexcept
{
    if (!prepared)
        return 0.0;

    // The soundboard's modes are independent second-order recurrences.
    // Keep their FP64 state and coefficients in contiguous arrays (SoA), and
    // keep bridge transfer rows zone-major. This exposes the long modal loops
    // to MSVC's auto-vectorizer without changing modal order or precision.
    const auto requestedPortBits = static_cast<unsigned int>(requestedBridgePortMask);
    const auto requestedAffinePortBits = static_cast<unsigned int>(
        requestedDiscreteAffinePortMask);
    requestedBridgePortMask = 0;
    requestedDiscreteAffinePortMask = 0;
    const auto activeForceBits = static_cast<unsigned int>(pendingBridgeForceMask);
    pendingBridgeForceMask = 0;
    std::array<std::size_t, bridgeZoneCount> activeForceZones {};
    std::size_t activeForceZoneCount = 0;
    auto forceBits = activeForceBits;
    while (forceBits != 0U && activeForceZoneCount < bridgeZoneCount)
    {
        activeForceZones[activeForceZoneCount++] =
            static_cast<std::size_t>(std::countr_zero(forceBits));
        forceBits &= forceBits - 1U;
    }
    std::array<std::size_t, bridgeZoneCount> requestedZones {};
    std::size_t requestedZoneCount = 0;
    auto requestedBits = requestedPortBits;
    while (requestedBits != 0U && requestedZoneCount < bridgeZoneCount)
    {
        requestedZones[requestedZoneCount++] =
            static_cast<std::size_t>(std::countr_zero(requestedBits));
        requestedBits &= requestedBits - 1U;
    }

    lastSampleInputWorkByBridgeZoneJoules.fill(0.0);
    lastSampleBridgeForceByZoneNewtons.fill(0.0);
    lastSampleDiscretePortVelocity.fill(0.0);
    lastSampleDiscretePortVelocityOffset.fill(0.0);
    nextSampleDiscretePortVelocityOffset.fill(0.0);
    nextSampleMidpointDisplacementOffset.fill(0.0);
    std::array<double, bridgeZoneCount> sampleInputWorkByZone {};
    if (discreteEnergyLedgerEnabled)
        for (std::size_t zone = 0; zone < bridgeZoneCount; ++zone)
            lastSampleBridgeForceByZoneNewtons[zone] = pendingZoneForces[zone];

    // Accumulate the modal input by contiguous zone rows before the
    // recurrence pass. The previous mode-major gather walked several distant
    // zone arrays for every mode and inhibited MSVC's vectorizer. This is the
    // same FP64 sum in the same ascending zone order, but each force row is now
    // a contiguous SAXPY over all retained modes. Scratch lives in Storage,
    // so the audio callback performs no allocation and retains all 1,083 modes.
    auto* const modalForces = storage->modalForceByMode.data();
    std::fill_n(modalForces, activeModes, 0.0);
    for (std::size_t forceZone = 0; forceZone < activeForceZoneCount; ++forceZone)
    {
        const auto zone = activeForceZones[forceZone];
        const auto force = pendingZoneForces[zone];
        const auto* const shape = storage->bridgeZoneShapesByZone[zone].data();
        for (std::size_t i = 0; i < activeModes; ++i)
            modalForces[i] += force * shape[i];
    }

    double pressurePascals = 0.0;
    for (std::size_t i = 0; i < activeModes; ++i)
    {
        const auto modalForce = modalForces[i];
        const auto current = storage->current[i];
        const auto previous = storage->previous[i];
        const auto radiusSquared = storage->radiusSquared[i];
        const auto recurrence = storage->recurrence[i];
        const auto next = recurrence * current - radiusSquared * previous
                        + modalForce * storage->forceToDisplacementScale[i];

        if (discreteEnergyLedgerEnabled)
        {
            // Exact per-mode discrete balance for S(q[n],q[n-1]):
            // S[n+1] = r^2 S[n] + W_net[n], with D[n]=(1-r^2)S[n].
            // W_net includes the phase-dependent cross term of the discrete
            // forcing map; it is not interchangeable with F*v sampled in
            // continuous time. Summing gives Delta S = sum(W_net)-sum(D).
            if (radiusSquared > 0.0 && std::isfinite(radiusSquared)
                && std::isfinite(recurrence))
            {
                const auto radius = std::sqrt(radiusSquared);
                const auto cosine = recurrence / (2.0 * radius);
                const auto sineSquared = 1.0 - cosine * cosine;
                if (radius > 0.0 && std::isfinite(radius)
                    && sineSquared > 0.0 && std::isfinite(sineSquared))
                {
                    const auto scale = 0.5 * storage->modes[i].modalMass
                        * storage->modes[i].angularFrequency
                        * storage->modes[i].angularFrequency / sineSquared;
                    const auto oldStorage = current * current
                        + radiusSquared * previous * previous
                        - recurrence * current * previous;
                    const auto newStorage = next * next
                        + radiusSquared * current * current
                        - recurrence * next * current;
                    const auto totalInputDisplacement =
                        modalForce * storage->forceToDisplacementScale[i];
                    const auto phaseTerm = recurrence * current
                        - 2.0 * radiusSquared * previous;
                    const auto forceScale = storage->forceToDisplacementScale[i];
                    for (std::size_t zone = 0; zone < bridgeZoneCount; ++zone)
                    {
                        const auto shape = storage->bridgeZoneShapesByZone[zone][i];
                        lastSampleDiscretePortVelocityOffset[zone] +=
                            sampleRate * scale * shape * forceScale * phaseTerm;
                        // The affine intercept for the following sample must
                        // use the state after this recurrence update, not the
                        // pre-update state used by the current sample's work.

                    }
                    modalDiscreteInputWorkJoules += scale
                        * (newStorage - radiusSquared * oldStorage);
                    // For u_total = sum(u_zone), the exact recurrence input
                    // work is scale * (u_total * phaseTerm + u_total^2).
                    // Assign each zone scale * (u_zone * phaseTerm
                    // + u_zone * u_total); summing zones is algebraically
                    // identical, including simultaneous-zone cross terms.
                    for (std::size_t forceZone = 0;
                         forceZone < activeForceZoneCount; ++forceZone)
                    {
                        const auto zone = activeForceZones[forceZone];
                        const auto zoneInputDisplacement =
                            pendingZoneForces[zone]
                            * storage->bridgeZoneShapesByZone[zone][i]
                            * storage->forceToDisplacementScale[i];
                        sampleInputWorkByZone[zone] += scale
                            * (zoneInputDisplacement * phaseTerm
                                + zoneInputDisplacement * totalInputDisplacement);
                    }
                    modalDiscreteDissipationJoules += scale
                        * (1.0 - radiusSquared) * oldStorage;
                }
            }
        }
        pressurePascals += storage->radiationVelocityScale[i] * (next - previous)
                         + storage->radiationDisplacementScale[i] * current;
        storage->previous[i] = storage->current[i];
        storage->current[i] = next;
    }

    if (discreteEnergyLedgerEnabled)
    {
        const auto sampleSeconds = 1.0 / sampleRate;
        for (std::size_t zone = 0; zone < bridgeZoneCount; ++zone)
        {
            const auto force = lastSampleBridgeForceByZoneNewtons[zone];
            const auto work = sampleInputWorkByZone[zone];
            lastSampleInputWorkByBridgeZoneJoules[zone] = work;
            modalDiscreteInputWorkByBridgeZoneJoules[zone] += work;
            if (force != 0.0 && std::isfinite(force) && std::isfinite(work))
            {
                const auto velocity = work / (force * sampleSeconds);
                lastSampleDiscretePortVelocity[zone] =
                    std::isfinite(velocity) ? velocity : 0.0;
            }
        }
    }

    // Keep bridge-port projection as a separate contiguous zone-major pass.
    // This exposes each long reduction to MSVC auto-vectorization; the fused
    // mode-major candidate was numerically sound but did not meet the
    // real-time gate consistently, so it is not retained.
    std::array<double, bridgeZoneCount> portDisplacement {};
    std::array<double, bridgeZoneCount> portVelocity {};
    for (std::size_t requested = 0; requested < requestedZoneCount; ++requested)
    {
        const auto zone = requestedZones[requested];
        const auto calculateAffineMap = (requestedAffinePortBits
            & (1U << static_cast<unsigned int>(zone))) != 0U;
        // Four independent FP64 reduction lanes shorten the dependency
        // chain in each full-modal projection. Every active mode still
        // contributes to both displacement and velocity; only the summation
        // order changes. This avoids the long serial accumulator chain that
        // dominates the measured 8-zone projection cost on MSVC.
        double displacement0 = 0.0, displacement1 = 0.0;
        double displacement2 = 0.0, displacement3 = 0.0;
        const auto* shape = storage->bridgeZoneShapesByZone[zone].data();
        // Reuse the cached previous projection when this port was requested
        // on the preceding sample. A newly connected port needs one explicit
        // projection of q[n-1], otherwise its first velocity would be biased.
        const auto projectPrevious = (projectedBridgePortMask
            & static_cast<std::uint8_t>(1U << static_cast<unsigned int>(zone))) == 0;
        double previous0 = 0.0, previous1 = 0.0;
        double previous2 = 0.0, previous3 = 0.0;
        double velocityOffset0 = 0.0, velocityOffset1 = 0.0;
        double velocityOffset2 = 0.0, velocityOffset3 = 0.0;
        double midpointOffset0 = 0.0, midpointOffset1 = 0.0;
        double midpointOffset2 = 0.0, midpointOffset3 = 0.0;
        std::size_t i = 0;
        for (; i + 3 < activeModes; i += 4)
        {
            const auto q0 = storage->current[i];
            const auto q1 = storage->current[i + 1];
            const auto q2 = storage->current[i + 2];
            const auto q3 = storage->current[i + 3];
            displacement0 += q0 * shape[i];
            displacement1 += q1 * shape[i + 1];
            displacement2 += q2 * shape[i + 2];
            displacement3 += q3 * shape[i + 3];
            if (calculateAffineMap)
            {
                const auto next0 = storage->recurrence[i] * q0
                    - storage->radiusSquared[i] * storage->previous[i];
                const auto next1 = storage->recurrence[i + 1] * q1
                    - storage->radiusSquared[i + 1] * storage->previous[i + 1];
                const auto next2 = storage->recurrence[i + 2] * q2
                    - storage->radiusSquared[i + 2] * storage->previous[i + 2];
                const auto next3 = storage->recurrence[i + 3] * q3
                    - storage->radiusSquared[i + 3] * storage->previous[i + 3];
                const auto phase0 = storage->recurrence[i] * q0
                    - 2.0 * storage->radiusSquared[i] * storage->previous[i];
                const auto phase1 = storage->recurrence[i + 1] * q1
                    - 2.0 * storage->radiusSquared[i + 1] * storage->previous[i + 1];
                const auto phase2 = storage->recurrence[i + 2] * q2
                    - 2.0 * storage->radiusSquared[i + 2] * storage->previous[i + 2];
                const auto phase3 = storage->recurrence[i + 3] * q3
                    - 2.0 * storage->radiusSquared[i + 3] * storage->previous[i + 3];
                velocityOffset0 += discretePortVelocityOffsetScale[i] * shape[i] * phase0;
                velocityOffset1 += discretePortVelocityOffsetScale[i + 1] * shape[i + 1] * phase1;
                velocityOffset2 += discretePortVelocityOffsetScale[i + 2] * shape[i + 2] * phase2;
                velocityOffset3 += discretePortVelocityOffsetScale[i + 3] * shape[i + 3] * phase3;
                midpointOffset0 += 0.5 * shape[i] * (q0 + next0);
                midpointOffset1 += 0.5 * shape[i + 1] * (q1 + next1);
                midpointOffset2 += 0.5 * shape[i + 2] * (q2 + next2);
                midpointOffset3 += 0.5 * shape[i + 3] * (q3 + next3);
            }
            if (projectPrevious)
            {
                previous0 += storage->previous[i] * shape[i];
                previous1 += storage->previous[i + 1] * shape[i + 1];
                previous2 += storage->previous[i + 2] * shape[i + 2];
                previous3 += storage->previous[i + 3] * shape[i + 3];
            }
        }
        for (; i < activeModes; ++i)
        {
            const auto q = storage->current[i];
            const auto qPrevious = storage->previous[i];
            displacement0 += q * shape[i];
            if (calculateAffineMap)
            {
                const auto next = storage->recurrence[i] * q
                    - storage->radiusSquared[i] * qPrevious;
                const auto phase = storage->recurrence[i] * q
                    - 2.0 * storage->radiusSquared[i] * qPrevious;
                velocityOffset0 += discretePortVelocityOffsetScale[i] * shape[i] * phase;
                midpointOffset0 += 0.5 * shape[i] * (q + next);
            }
            if (projectPrevious)
                previous0 += qPrevious * shape[i];
        }
        if (calculateAffineMap)
        {
            nextSampleDiscretePortVelocityOffset[zone] =
                (velocityOffset0 + velocityOffset1)
                + (velocityOffset2 + velocityOffset3);
            nextSampleMidpointDisplacementOffset[zone] =
                (midpointOffset0 + midpointOffset1)
                + (midpointOffset2 + midpointOffset3);
        }
        portDisplacement[zone] = (displacement0 + displacement1)
                              + (displacement2 + displacement3);
        const auto previousDisplacement = projectPrevious
            ? (previous0 + previous1) + (previous2 + previous3)
            : bridgeZoneDisplacement[zone];
        // Difference consecutive projections of the same linear modal
        // functional. After the first request this removes the second full
        // modal reduction and the duplicate zone-major velocity transfer.
        portVelocity[zone] = (portDisplacement[zone] - previousDisplacement)
                           * sampleRate;
    }
    bridgeZoneDisplacement = portDisplacement;
    bridgeZoneVelocity = portVelocity;
    projectedBridgePortMask = static_cast<std::uint8_t>(requestedPortBits);
    pendingZoneForces.fill(0.0);
    return std::isfinite(pressurePascals) ? pressurePascals : 0.0;
}

double Soundboard::modalEnergyDiagnosticJoules() const noexcept
{
    if (!prepared || !storage || !std::isfinite(sampleRate) || sampleRate <= 0.0)
        return 0.0;

    // A transparent mechanical-energy proxy for diagnostics only:
    // qdot is estimated by the backward difference of the recurrence state.
    // The recurrence's exact discrete energy/work balance is not asserted here.
    double energy = 0.0;
    const auto inverseStep = sampleRate;
    for (std::size_t i = 0; i < activeModes; ++i)
    {
        const auto& mode = storage->modes[i];
        const auto displacement = storage->current[i];
        const auto velocity = (storage->current[i] - storage->previous[i]) * inverseStep;
        energy += 0.5 * mode.modalMass * velocity * velocity
            + 0.5 * mode.modalMass * mode.angularFrequency * mode.angularFrequency
                * displacement * displacement;
    }
    return std::isfinite(energy) ? energy : 0.0;
}

double Soundboard::modalDiscreteStorageDiagnosticJoules() const noexcept
{
    if (!prepared || !storage || !std::isfinite(sampleRate) || sampleRate <= 0.0)
        return 0.0;

    // For q[n+1] = 2 r cos(phi) q[n] - r^2 q[n-1] in free decay,
    // S[n] = q[n]^2 + r^2 q[n-1]^2 - 2 r cos(phi) q[n]q[n-1]
    // is positive and satisfies S[n+1] = r^2 S[n] exactly. Scale this
    // recurrence storage to joules using the continuous modal stiffness.
    // This is a state-storage diagnostic only: forced input work and
    // radiation/damping output work are not accumulated by this function.
    double energy = 0.0;
    for (std::size_t i = 0; i < activeModes; ++i)
    {
        const auto& mode = storage->modes[i];
        const auto radius = std::sqrt(storage->radiusSquared[i]);
        if (!(radius > 0.0) || !std::isfinite(radius))
            continue;

        const auto cosine = storage->recurrence[i] / (2.0 * radius);
        const auto sineSquared = 1.0 - cosine * cosine;
        if (!(sineSquared > 0.0) || !std::isfinite(sineSquared))
            continue;

        const auto current = storage->current[i];
        const auto previous = storage->previous[i];
        const auto recurrenceStorage = current * current
            + storage->radiusSquared[i] * previous * previous
            - storage->recurrence[i] * current * previous;
        const auto scale = 0.5 * mode.modalMass * mode.angularFrequency
            * mode.angularFrequency / sineSquared;
        energy += scale * recurrenceStorage;
    }
    return std::isfinite(energy) && energy >= 0.0 ? energy : 0.0;
}

double Soundboard::modalFrequency(std::size_t index) const noexcept
{
    return index < activeModes ? storage->modes[index].frequency : 0.0;
}

double Soundboard::modeShapeAt(std::size_t index, double normalizedX,
                               double normalizedY) const noexcept
{
    if (index >= activeModes || !std::isfinite(normalizedX) || !std::isfinite(normalizedY))
        return 0.0;
    const auto& mode = storage->modes[index];
    return clampedBeamShape(mode.bridgeModeX, normalizedX, mode.shapeScaleX)
         * clampedBeamShape(mode.bridgeModeY, normalizedY, mode.shapeScaleY);
}

Soundboard::Mobility Soundboard::mobilityAt(double normalizedX, double normalizedY,
                                             double frequencyHz) const noexcept
{
    Mobility result;
    if (!prepared || !std::isfinite(normalizedX) || !std::isfinite(normalizedY)
        || !std::isfinite(frequencyHz) || frequencyHz <= 0.0)
        return result;

    constexpr double piLocal = 3.1415926535897932384626433832795;
    constexpr double length = 1.70;
    constexpr double width = 1.30;
    const auto x = std::clamp(normalizedX, 0.0, 1.0) * length;
    const auto y = std::clamp(normalizedY, 0.0, 1.0) * width;
    const auto omega = 2.0 * piLocal * frequencyHz;
    std::complex<double> mobility {};
    for (std::size_t i = 0; i < activeModes; ++i)
    {
        const auto& mode = storage->modes[i];
        const auto shape = clampedBeamShape(mode.bridgeModeX, x / length, mode.shapeScaleX)
                         * clampedBeamShape(mode.bridgeModeY, y / width, mode.shapeScaleY);
        const auto denominator = std::complex<double>(
            mode.angularFrequency * mode.angularFrequency - omega * omega,
            mode.lossFactor * mode.angularFrequency * omega);
        mobility += std::complex<double>(0.0, omega) * shape * shape
                  / (mode.modalMass * denominator);
    }
    result.conductanceSecondsPerKg = mobility.real();
    result.susceptanceSecondsPerKg = mobility.imag();
    return result;
}

Soundboard::RadiationTransfer Soundboard::radiationTransferForMode(std::size_t index) const noexcept
{
    if (index >= activeModes)
        return {};
    return { storage->modes[index].radiationWeightReal, storage->modes[index].radiationWeightImag };
}

double Soundboard::modalLossFactor(std::size_t index) const noexcept
{
    return index < activeModes ? storage->modes[index].lossFactor : 0.0;
}

double Soundboard::modalMassKg(std::size_t index) const noexcept
{
    return index < activeModes ? storage->modes[index].modalMass : 0.0;
}

double Soundboard::modalT60Seconds(std::size_t index) const noexcept
{
    if (index >= activeModes || storage->modes[index].lossFactor <= 0.0
        || storage->modes[index].angularFrequency <= 0.0)
        return 0.0;
    const auto sigma = 0.5 * storage->modes[index].lossFactor * storage->modes[index].angularFrequency;
    return std::log(1000.0) / sigma;
}

double Soundboard::render(double bridgeForceNewtons) noexcept
{
    addBridgeForce(bridgeForceNewtons, 0.5);
    return render();
}

} // namespace gameand::physics
