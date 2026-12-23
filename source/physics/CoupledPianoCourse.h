#pragma once

#include <array>
#include <cstddef>

namespace gameand::physics
{
// One physical piano course: a single hammer contacts one, two, or three
// independent stiff strings; all string terminations share one moving bridge
// coordinate. The production processor solves the eight shared soundboard
// bridge-zone reactions with a sample-level fixed-point solve using the
// board's next-sample discrete port maps. Each course trial is replayed from
// its pre-sample dynamic state, and the shared board advances once after the
// converged forces are committed. This is not a common internal-substep-grid
// monolithic course/board solve, and global energy closure remains unproven.
class CoupledPianoCourse
{
public:
    static constexpr std::size_t maximumStrings = 3;
    static constexpr std::size_t maximumModesPerString = 32;
    static constexpr std::size_t maximumBoardModes = 8;

    struct StringParameters
    {
        double lengthMetres = 0.4;
        double tensionNewtons = 680.0;
        double linearDensityKgPerMetre = 0.0055;
        double bendingStiffnessNm2 = 0.00012;
        double sigma0PerSecond = 0.2;
        double sigma1MetresSquaredPerSecond = 0.0;
        double strikePosition = 0.13;
        double hammerRadiusMetres = 0.011;
        double detuningRatio = 1.0;
        // Modal dashpot representation of the felt damper. Position is a
        // fraction of speaking length from the agraffe; width is physical.
        double damperPosition = 0.14;
        double damperWidthMetres = 0.02;
        // c/(2*sqrt(T*mu)); 0.1 is a provisional Disklavier-derived prior.
        double damperStrength = 0.1;
    };

    struct BoardModeParameters
    {
        double frequencyHz = 75.0;
        double dampingRatio = 0.0;
        double modalMassKg = 0.05;
        double bridgeShape = 1.0;
    };

    // Trapezoidal endpoint-power integral over the course's existing
    // velocity-Verlet substeps. These are modeled loss estimates, not an
    // exact discrete-time global energy-balance identity.
    struct DissipationWorkBreakdown
    {
        double stringModalDampingJoules = 0.0;
        double bridgeDampingJoules = 0.0;
        double internalBoardModalDampingJoules = 0.0;
        double bridgeContactDashpotJoules = 0.0;
        double feltMemoryRelaxationJoules = 0.0;

        double totalJoules() const noexcept
        {
            return stringModalDampingJoules + bridgeDampingJoules
                + internalBoardModalDampingJoules
                + bridgeContactDashpotJoules + feltMemoryRelaxationJoules;
        }
    };

    // Signed, opt-in bookkeeping for the unilateral hammer/string interface.
    // These terms are energy-balance mismatch terms, not physical damping.
    struct HammerContactEnergyAudit
    {
        double finitePatchModalForceMismatchWorkJoules = 0.0;
        double unilateralContactForceMismatchWorkJoules = 0.0;
        double feltPotentialRemovedAtForceSeparationJoules = 0.0;

        double explainedImpactResidualJoules() const noexcept
        {
            return finitePatchModalForceMismatchWorkJoules
                + unilateralContactForceMismatchWorkJoules
                - feltPotentialRemovedAtForceSeparationJoules;
        }
    };

    struct Parameters
    {
        double sampleRate = 48000.0;
        // Multiplies the stability-selected internal integration rate. Used for
        // deterministic temporal-convergence tests; keep at 1 for normal use.
        int integrationOversampling = 1;
        std::size_t stringCount = 3;
        std::array<StringParameters, maximumStrings> strings {};
        double hammerMassKg = 0.008;
        double hammerGapMetres = 0.002;
        double feltForceScaleNewtons = 2.0e8;
        double feltCompressionScaleMetres = 1.0;
        double feltExponent = 2.5;
        // Exponential hereditary felt memory: tau*z_dot = u^p-z,
        // F=F0*(u^p-epsilon*z). Epsilon=0 disables hysteresis.
        double feltRelaxationSeconds = 0.00025;
        double feltHysteresisRatio = 0.0;
        double damperFallTimeSeconds = 0.015;
        double damperLiftTimeSeconds = 0.005;
        double bridgeMassKg = 0.12;
        double bridgeAngularFrequency = 2.0 * 3.14159265358979323846 * 180.0;
        double bridgeLossPerSecond = 0.5;
        // Optional reciprocal bridge-to-soundboard modal coupling.
        // Frequencies/damping can be literature-informed; modal masses and
        // point residues must be fitted to a specific board before use.
        std::size_t boardModeCount = 0;
        std::array<BoardModeParameters, maximumBoardModes> boardModes {};
        double bridgeContactStiffnessNPerM = 0.0;
        double bridgeContactDampingNsPerM = 0.0;
    };

    bool prepare(const Parameters& parameters) noexcept;
    void reset() noexcept;
    void strike(double hammerVelocityMetresPerSecond) noexcept;
    void release() noexcept;
    void setDamperContactTarget(double contact) noexcept;
    // Opt-in, allocation-free per-output-sample accounting of modeled course losses.
    // It observes the existing integration; it does not alter the mechanics.
    void setDissipationLedgerEnabled(bool enabled) noexcept;
    DissipationWorkBreakdown lastSampleDissipationWorkJoules() const noexcept
    {
        return lastSampleDissipation;
    }
    HammerContactEnergyAudit lastSampleHammerContactEnergyAudit() const noexcept
    {
        return lastSampleHammerContactEnergyAuditSnapshot;
    }
    // Restore time-varying state into a workspace prepared with matching immutable course parameters.
    bool copyDynamicStateFrom(const CoupledPianoCourse& source) noexcept;
    double renderOneSample() noexcept;
    void setExternalBoardPortState(double displacementMetres,
                                   double velocityMetresPerSecond) noexcept;

    double storedEnergyJoules() const noexcept;
    double hammerContactForceNewtons() const noexcept { return lastTotalHammerForce; }
    double bridgeDisplacementMetres() const noexcept { return bridgePosition; }
    double bridgeVelocityMetresPerSecond() const noexcept { return bridgeVelocity; }
    double boardPointDisplacementMetres() const noexcept;
    double boardPointVelocityMetresPerSecond() const noexcept;
    double bridgeContactForceNewtons() const noexcept { return lastBridgeContactForce; }
    // Time-average of the interface reaction over the most recently integrated
    // output sample. Its impulse matches the trapezoidal internal-substep force
    // integral and is the load supplied to the once-per-sample shared board.
    double bridgeContactForceSampleAverageNewtons() const noexcept
    {
        return lastBridgeContactForceSampleAverage;
    }
    // Signed discrete work accumulated over the latest output sample.
    // Course work uses the force acting on the course (-F_contact) times
    // bridge velocity; board work uses +F_contact times board-port velocity.
    // Relative work is F_contact * (v_course - v_board). Their exact
    // quadrature identity is W_course + W_board = -W_relative.
    double bridgeContactCoursePortWorkJoules() const noexcept
    {
        return lastBridgeContactCoursePortWork;
    }
    double bridgeContactBoardPortWorkJoules() const noexcept
    {
        return lastBridgeContactBoardPortWork;
    }
    double bridgeContactRelativePortWorkJoules() const noexcept
    {
        return lastBridgeContactRelativePortWork;
    }
    double bridgeContactRelativeVelocityMetresPerSecond() const noexcept
    {
        return lastBridgeContactRelativeVelocity;
    }
    // Instantaneous non-negative loss in the bridge/board interface dashpot.
    double bridgeContactDissipationWatts() const noexcept
    {
        return p.bridgeContactDampingNsPerM
            * lastBridgeContactRelativeVelocity * lastBridgeContactRelativeVelocity;
    }
    // Net force transferred from this complete string course into its shared bridge.
    double bridgeDriveForceNewtons() const noexcept { return lastBridgeDriveForce; }
    std::size_t activeModes(std::size_t stringIndex) const noexcept;
    double modalFrequencyHz(std::size_t stringIndex, std::size_t modeIndex) const noexcept;
    double hammerContactHalfWidthMetres(std::size_t stringIndex) const noexcept;
    double damperContactAmount() const noexcept { return damperContact; }
    double modalDamperDecayRatePerSecond(std::size_t stringIndex,
                                         std::size_t modeIndex) const noexcept;
    double modalHammerForceShape(std::size_t stringIndex, std::size_t modeIndex) const noexcept;
    int internalSubsteps() const noexcept { return substeps; }
    bool isPrepared() const noexcept { return prepared; }
    bool hammerContactActive() const noexcept { return hammerActive; }

private:
    static constexpr double pi = 3.1415926535897932384626433832795;
    using ModeArray = std::array<std::array<double, maximumModesPerString>, maximumStrings>;

    void evaluate(const ModeArray& q, const ModeArray& qv,
                  const std::array<double, maximumStrings>& feltPower,
                  double bridgeX, double bridgeV,
                  const std::array<double, maximumBoardModes>& boardX,
                  const std::array<double, maximumBoardModes>& boardV,
                  const std::array<double, maximumStrings>& feltMemory,
                  ModeArray& qAcceleration, double& hammerAcceleration,
                  double& bridgeAcceleration,
                  std::array<double, maximumBoardModes>& boardAcceleration,
                  double& totalContactForce, double& bridgeContactForce,
                  double& bridgeContactRelativeVelocity,
                  double& stringBridgeDriveForce) const noexcept;
    double stringAtStrike(const ModeArray& q, std::size_t stringIndex) const noexcept;
    double contactHalfWidth(const ModeArray& q, std::size_t stringIndex) const noexcept;

    Parameters p {};
    ModeArray position {}, velocity {}, stiffness {}, damping {}, damperDecayRates {}, damperDampingCoefficient {}, modalMass {}, coupling {}, inverseModalMass {}, stiffnessPerMass {}, dampingPerMass {}, damperDampingPerMass {}, couplingPerMass {}, strikeShape {}, frequencies {};
    std::array<std::size_t, maximumStrings> modeCounts {};
    std::array<double, maximumStrings> feltMemory {};
    std::array<double, maximumBoardModes> boardPosition {}, boardVelocity {};
    std::array<double, maximumBoardModes> boardOmega {}, boardDamping {}, boardMass {}, boardShape {};
    double hammerPosition = 0.0, hammerVelocity = 0.0;
    double bridgePosition = 0.0, bridgeVelocity = 0.0;
    double bridgeEffectiveMass = 0.0, bridgeStiffness = 0.0, bridgeDamping = 0.0;
    double schurComplement = 0.0;
    double lastTotalHammerForce = 0.0;
    double lastBridgeContactForce = 0.0;
    double lastBridgeContactForceSampleAverage = 0.0;
    double lastBridgeContactCoursePortWork = 0.0;
    double lastBridgeContactBoardPortWork = 0.0;
    double lastBridgeContactRelativePortWork = 0.0;
    double lastBridgeContactRelativeVelocity = 0.0;
    double lastBridgeDriveForce = 0.0;
    DissipationWorkBreakdown lastSampleDissipation {};
    HammerContactEnergyAudit lastSampleHammerContactEnergyAuditSnapshot {};
    bool dissipationLedgerEnabled = false;
    bool released = false;
    double stepSeconds = 1.0 / 48000.0;
    double feltMemoryDecay = 0.0, feltMemoryOneMinusDecay = 0.0, feltMemoryRamp = 0.0;
    double damperContact = 1.0, damperContactTarget = 1.0;
    double damperContactDecay = 0.0, damperLiftDecay = 0.0;
    int substeps = 1;
    bool externalBoardPortActive = false;
    double externalBoardDisplacement = 0.0, externalBoardVelocity = 0.0;
    bool hammerActive = false, prepared = false;
};
} // namespace gameand::physics
