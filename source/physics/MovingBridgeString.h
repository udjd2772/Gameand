#pragma once

#include <array>
#include <cstddef>

namespace gameand::physics
{
// Reduced-order transverse piano-string model with a genuinely moving bridge
// endpoint. The string displacement is y(x,t)=sum(q_n sin(n*pi*x/L))+b(t)*x/L.
// q_n have fixed-end sine shapes; b is the shared bridge attachment coordinate.
// The resulting generalized mass matrix includes the string/bridge inertial
// cross terms. This is an isolated mechanics foundation, not yet a calibrated
// piano bridge admittance or soundboard/radiation model.
class MovingBridgeString
{
public:
    static constexpr std::size_t maximumModes = 24;
    static constexpr std::size_t maximumDofs = maximumModes + 2; // hammer, string modes, bridge

    struct Parameters
    {
        double sampleRate = 48000.0;
        double lengthMetres = 0.4;
        double tensionNewtons = 680.0;
        double linearDensityKgPerMetre = 0.0055;
        double bendingStiffnessNm2 = 0.00012;
        double stringLossPerSecond = 0.35;
        double frequencyDependentLoss = 1.0e-8;
        double hammerMassKg = 0.008;
        double feltStiffness = 2.0e8;
        double feltExponent = 2.5;
        double initialHammerGapMetres = 0.002;
        double strikePosition = 0.13;
        double bridgeMassKg = 0.12;
        double bridgeAngularFrequency = 2.0 * 3.14159265358979323846 * 180.0;
        double bridgeLossPerSecond = 0.5;
    };

    bool prepare(const Parameters& parameters) noexcept;
    void reset() noexcept;
    void strike(double hammerVelocityMetresPerSecond) noexcept;
    double renderOneSample() noexcept;

    double totalStoredEnergyJoules() const noexcept;
    double hammerContactForceNewtons() const noexcept { return lastContactForce; }
    double bridgeDisplacementMetres() const noexcept;
    double bridgeVelocityMetresPerSecond() const noexcept;
    double bridgeReactionForceNewtons() const noexcept;
    double modalFrequencyHz(std::size_t mode) const noexcept;
    std::size_t activeModes() const noexcept { return modeCount; }
    int internalSubsteps() const noexcept { return substeps; }
    bool isPrepared() const noexcept { return prepared; }

private:
    using Vector = std::array<double, maximumDofs>;
    using Matrix = std::array<double, maximumDofs * maximumDofs>;

    static constexpr double pi = 3.1415926535897932384626433832795;
    static constexpr std::size_t matrixIndex(std::size_t row, std::size_t column) noexcept
    {
        return row * maximumDofs + column;
    }

    bool invertMassMatrix() noexcept;
    void evaluateAcceleration(const Vector& position, const Vector& velocity,
                              Vector& acceleration, double& contactForce) const noexcept;
    double stringDisplacementAtStrike(const Vector& position) const noexcept;

    Parameters p {};
    Vector position {};
    Vector velocity {};
    Vector stiffness {};
    Vector damping {};
    Matrix inverseMass {};
    std::array<double, maximumModes> frequencies {};
    std::array<double, maximumModes> strikeShapes {};
    std::size_t modeCount = 0;
    std::size_t bridgeIndex = 0;
    int substeps = 1;
    double substepSeconds = 1.0 / 192000.0;
    double lastContactForce = 0.0;
    bool prepared = false;
    bool hammerActive = false;
};
} // namespace gameand::physics
