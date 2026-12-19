#include "CoupledOrthotropicPlateSoundboard.h"
#include "OrthotropicPlateMaterial.h"

#include <cmath>
#include <cstdlib>
#include <iostream>

using namespace gameand::physics;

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
    OrthotropicPlateMaterial spruce { 15.8e9, 0.85e9, 0.84e9, 0.3, 0.01 };
    OrthotropicPlateBendingRigidity bending {};
    require(spruce.calculateBendingRigidity(bending),
        "soundboard material must produce a valid bending tensor");

    CoupledOrthotropicPlateSoundboard::Parameters p;
    p.plate.elementsX = 4;
    p.plate.elementsY = 4;
    p.plate.lengthXMetres = 1.70;
    p.plate.lengthYMetres = 1.30;
    p.plate.arealDensityKgPerSquareMetre = 7.0;
    p.plate.bendingRigidity = bending;
    p.plate.elementMaterialAnglesRadians.assign(16, 0.23);
    p.sampleRate = 48000.0;
    p.plate.eigen.modeCount = 6;
    p.plate.eigen.maximumIterations = 36;
    p.plate.eigen.maximumMassSolveIterations = 600;
    p.plate.eigen.eigenTolerance = 1.0e-9;
    p.plate.eigen.massSolveTolerance = 1.0e-11;
    require(CoupledOrthotropicPlateEigenmodes::makeClampedPerimeterDofs(
            4, 4, p.plate.fixedDofIndices),
        "test plate boundary constraints must be valid");
    p.bridgePorts = { { 0.35, 0.12 }, { 0.65, 0.12 } };
    p.radiationQuadratureX = 8;
    p.radiationQuadratureY = 8;
    p.radiationObservationDistanceMetres = 0.01;

    CoupledOrthotropicPlateSoundboard board;
    require(board.prepare(p),
        "time-domain soundboard must prepare from the coupled 2-D eigenmodes");
    require(board.activeModeCount() == 6,
        "soundboard must retain the configured coupled eigenmode count");
    require(board.modalFrequency(0) > 0.0
            && board.modalFrequency(1) > board.modalFrequency(0),
        "soundboard modal frequencies must come from the sorted plate eigenpairs");

    // Use a geometrically smaller plate so the six requested candidate modes
    // straddle the 0.45*fs cutoff. This verifies actual spectral pruning and
    // the DOF-major eigenvector-column compaction, independently of the
    // production board whose first 48 modes all happen to lie below 9.9225 kHz.
    auto cutoffParameters = p;
    cutoffParameters.sampleRate = 22050.0;
    cutoffParameters.plate.lengthXMetres = 0.085;
    cutoffParameters.plate.lengthYMetres = 0.065;
    CoupledOrthotropicPlateSoundboard cutoffBoard;
    require(cutoffBoard.prepare(cutoffParameters),
        "low-rate board with candidate modes above cutoff must prepare");
    require(cutoffBoard.activeModeCount() > 0
            && cutoffBoard.activeModeCount() < cutoffParameters.plate.eigen.modeCount,
        "low-rate modal recurrence must remove candidate eigenmodes above 0.45*fs");
    require(cutoffBoard.modalFrequency(cutoffBoard.activeModeCount() - 1)
                < 0.45 * cutoffParameters.sampleRate,
        "every retained low-rate eigenmode must be strictly below the anti-alias cutoff");

    auto rayleighParameters = p;
    rayleighParameters.massProportionalDampingPerSecond = 0.4;
    rayleighParameters.stiffnessProportionalDampingSeconds = 1.0e-9;
    CoupledOrthotropicPlateSoundboard rayleighBoard;
    require(rayleighBoard.prepare(rayleighParameters),
        "Rayleigh-damped coupled plate must prepare with finite nonnegative coefficients");
    require(rayleighBoard.modalDecayRatePerSecond(0) > 0.0
            && rayleighBoard.modalDecayRatePerSecond(5)
                > rayleighBoard.modalDecayRatePerSecond(0),
        "stiffness-proportional damping must increase high-frequency modal decay");
    require(rayleighBoard.modalT60Seconds(5) > 0.0
            && rayleighBoard.modalT60Seconds(5)
                < rayleighBoard.modalT60Seconds(0),
        "frequency-dependent modal damping must produce shorter high-mode T60");
    auto invalidDamping = rayleighParameters;
    invalidDamping.stiffnessProportionalDampingSeconds = -1.0e-9;
    CoupledOrthotropicPlateSoundboard invalidRayleighBoard;
    require(!invalidRayleighBoard.prepare(invalidDamping),
        "negative Rayleigh damping coefficients must be rejected");

    const auto midpointOffset0 =
        board.midpointDisplacementOffsetForNextSampleAtBridgePort(0);
    const auto velocityOffset0 =
        board.discretePortVelocityOffsetForNextSampleAtBridgePort(0);
    const auto velocityCompliance00 =
        board.discretePortVelocityComplianceAtBridgePorts(0, 0);
    const auto velocityCompliance01 =
        board.discretePortVelocityComplianceAtBridgePorts(0, 1);
    const auto midpointCompliance00 =
        board.midpointDisplacementComplianceAtBridgePorts(0, 0);
    const auto midpointCompliance01 =
        board.midpointDisplacementComplianceAtBridgePorts(0, 1);
    require(midpointCompliance00 > 0.0 && std::isfinite(midpointCompliance01),
        "coupled bridge ports must expose a finite positive midpoint compliance");
    require(velocityCompliance00 > 0.0 && std::isfinite(velocityCompliance01)
            && std::isfinite(velocityOffset0),
        "force-conjugate bridge velocity map must expose finite affine coefficients");
    const double simultaneousForces[] { 12.0, -3.0 };
    require(std::abs(velocityCompliance01
                     - board.discretePortVelocityComplianceAtBridgePorts(1, 0))
                < 1.0e-12 * std::max(1.0, std::abs(velocityCompliance01)),
        "simultaneous bridge-port velocity compliance must be reciprocal");
    const auto energyBeforeImpact = board.modalDiscreteStorageEnergyJoules();
    const auto inputWork = board.discreteInputWorkJoulesForNextSample(
        simultaneousForces, 2);
    const auto expectedDissipation =
        board.discreteDissipationJoulesForNextSample(simultaneousForces, 2);
    require(energyBeforeImpact == 0.0 && inputWork > 0.0
            && expectedDissipation >= 0.0 && std::isfinite(expectedDissipation),
        "initial ZOH plate state must have zero storage and nonnegative interval loss");
    const auto predictedDiscreteVelocity = board.predictDiscretePortVelocityAtBridgePort(
        0, simultaneousForces, 2);
    require(std::abs(predictedDiscreteVelocity
                     - (velocityOffset0 + velocityCompliance00 * 12.0
                        + velocityCompliance01 * -3.0)) < 1.0e-12,
        "simultaneous bridge-force predictor must evaluate the complete affine port map");
    require(board.predictDiscretePortVelocityAtBridgePort(0, simultaneousForces, 1) == 0.0,
        "multi-port predictor must reject an incomplete force vector");
    require(board.addBridgeForce(0, 12.0),
        "first bridge port must accept a finite point force");
    require(board.addBridgeForce(1, -3.0),
        "second bridge port must accept a finite point force");
    const auto radiation = board.render();
    require(std::isfinite(radiation),
        "coupled soundboard render must produce finite radiating velocity");
    require(std::isfinite(board.lastRadiationVolumeVelocityCubicMetresPerSecond())
            && std::isfinite(board.lastRadiatedPressurePascals()),
        "surface radiation must produce finite volume velocity and delayed far-field pressure");
    const auto expectedVolumeVelocity = p.plate.lengthXMetres
        * p.plate.lengthYMetres * radiation;
    require(std::abs(board.lastRadiationVolumeVelocityCubicMetresPerSecond()
                     - expectedVolumeVelocity)
                < std::max(1.0e-15, std::abs(expectedVolumeVelocity) * 1.0e-12),
        "radiating-area velocity integral must equal plate area times mean normal velocity");

    // Capture every first-step quantity before advancing the delayed acoustic
    // history. A second unforced render changes the port velocity and storage.
    const auto displacement = board.displacementAtBridgePort(0);
    const auto bridgeVelocity = board.velocityAtBridgePort(0);
    const auto discretePortVelocity = board.discretePortVelocityAtBridgePort(0);
    const auto energyAfterImpact = board.modalDiscreteStorageEnergyJoules();
    const auto predictedMidpoint = midpointOffset0
        + midpointCompliance00 * 12.0 + midpointCompliance01 * -3.0;
    require(std::abs(predictedMidpoint - 0.5 * displacement) < 1.0e-11,
        "affine midpoint bridge map must reproduce the first rendered force response");
    const auto predictedPortVelocity = velocityOffset0
        + velocityCompliance00 * 12.0 + velocityCompliance01 * -3.0;
    require(std::abs(discretePortVelocity - predictedPortVelocity)
                < std::max(1.0e-12, std::abs(predictedPortVelocity) * 1.0e-10),
        "force-conjugate discrete port velocity must match the exact affine recurrence map");
    require(std::isfinite(12.0 * discretePortVelocity / p.sampleRate),
        "force-conjugate port work must remain finite");
    require(std::abs((energyAfterImpact - energyBeforeImpact)
                     - (inputWork - expectedDissipation))
                < std::max(1.0e-12, std::abs(inputWork) * 1.0e-9),
        "coupled plate discrete storage change must equal port input work minus exact recurrence dissipation");
    double expectedPhysicalBridgeVelocity = 0.0;
    for (std::size_t mode = 0; mode < board.activeModeCount(); ++mode)
    {
        const auto omega = 2.0 * 3.1415926535897932384626433832795
            * board.modalFrequency(mode);
        const auto sigma = 0.5 * board.modalLossFactor(mode) * omega;
        const auto dampedOmega = std::sqrt(std::max(0.0,
            omega * omega - sigma * sigma));
        const auto decay = std::exp(-sigma / p.sampleRate);
        const auto sineOverDamped = dampedOmega > omega * 1.0e-10
            ? std::sin(dampedOmega / p.sampleRate) / dampedOmega
            : 1.0 / p.sampleRate;
        const auto rowShape = board.modeShapeAt(mode, 0.35, 0.12);
        const auto columnShape = board.modeShapeAt(mode, 0.65, 0.12);
        const auto modalForce = 12.0 * rowShape - 3.0 * columnShape;
        expectedPhysicalBridgeVelocity += rowShape * decay
            * sineOverDamped * modalForce / board.modalMassKg(mode);
    }
    require(std::isfinite(bridgeVelocity)
            && std::abs(bridgeVelocity - expectedPhysicalBridgeVelocity)
                <= std::max(1.0e-15,
                    std::abs(expectedPhysicalBridgeVelocity) * 2.0e-10),
        "physical bridge velocity must match the exact endpoint velocity state");
    require(std::abs(discretePortVelocity - displacement * p.sampleRate)
                <= std::max(1.0e-12,
                    std::abs(discretePortVelocity) * 2.0e-10),
        "force-conjugate interval-average velocity must match displacement change over the output interval");
    require(std::isfinite(displacement) && std::abs(displacement) > 0.0,
        "bridge point force must excite the coupled plate modal state");

    (void) board.render();
    require(std::isfinite(board.lastRadiatedPressurePascals())
            && std::abs(board.lastRadiatedPressurePascals()) > 0.0,
        "delayed far-field monopole pressure must respond after the acoustic propagation delay");
    require(!board.addBridgeForce(2, 1.0),
        "out-of-range bridge port must be rejected");

    double peak = std::abs(displacement);
    for (int sample = 0; sample < 12000; ++sample)
    {
        board.render();
        peak = std::max(peak, std::abs(board.displacementAtBridgePort(0)));
    }
    const auto tail = std::abs(board.displacementAtBridgePort(0));
    require(tail < peak,
        "damped coupled plate response must decay after the bridge force is removed");

    board.reset();
    require(board.displacementAtBridgePort(0) == 0.0,
        "reset must clear all coupled modal displacement state");

    std::cout << "coupled orthotropic plate soundboard: PASS; modes="
              << board.activeModeCount() << ", first-Hz="
              << board.modalFrequency(0) << '\n';
    return 0;
}
