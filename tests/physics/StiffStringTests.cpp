#include "StiffString.h"

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <iostream>
#include <limits>

using gameand::physics::StiffString;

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
    StiffString string;
    StiffString::Parameters p;
    require(string.prepare(48000.0, p), "default string parameters must be stable at 48 kHz");
    require(string.stabilityMargin() > 0.0, "stability margin must be positive");

    string.strike(2.0);
    double peak = 0.0;
    bool observedContact = false;
    for (int i = 0; i < 48000; ++i)
    {
        const auto y = string.renderOneSample();
        require(std::isfinite(y), "solver output must remain finite");
        peak = std::max(peak, std::abs(y));
        observedContact = observedContact || string.lastHammerForceNewtons() > 0.0;
    }
    require(observedContact, "hammer must transfer force to the string");
    require(peak > 1.0e-8, "a strike must produce a non-zero bridge response");

    string.reset();
    for (int i = 0; i < 1000; ++i)
        require(std::abs(string.renderOneSample()) < 1.0e-15, "reset state must be silent");

    StiffString::Parameters invalid = p;
    invalid.lengthMetres = 0.0;
    require(!string.prepare(48000.0, invalid), "invalid physical geometry must be rejected");
    invalid = p;
    invalid.sigma0PerSecond = std::numeric_limits<double>::quiet_NaN();
    require(!string.prepare(48000.0, invalid), "NaN damping must be rejected");
    invalid = p;
    invalid.feltDamping = std::numeric_limits<double>::infinity();
    require(!string.prepare(48000.0, invalid), "infinite hammer damping must be rejected");
    invalid = p;
    invalid.sigma1MetresSquaredPerSecond = -1.0;
    require(!string.prepare(48000.0, invalid), "negative frequency-dependent loss must be rejected");

    // High-register case corresponding approximately to MIDI note 127.
    StiffString highString;
    StiffString::Parameters high = p;
    high.lengthMetres = 0.18;
    const auto highFrequency = 12543.85;
    const auto waveNumber = 3.14159265358979323846 / high.lengthMetres;
    const auto omega = 2.0 * 3.14159265358979323846 * highFrequency;
    const auto waveNumberSquared = waveNumber * waveNumber;
    high.linearDensityKgPerMetre = (high.tensionNewtons * waveNumberSquared
        + high.bendingStiffnessNm2 * waveNumberSquared * waveNumberSquared) / (omega * omega);
    require(highString.prepare(48000.0, high), "high-register string must find a stable adaptive grid");
    require(highString.activeSpatialNodes() >= 3
            && highString.activeSpatialNodes() <= StiffString::nodeCount,
            "adaptive spatial node count must stay within fixed storage");
    require(highString.internalSubsteps() >= 1, "internal substep count must be valid");
    highString.strike(4.0);
    bool observedHighContact = false;
    for (int i = 0; i < 48000; ++i)
    {
        require(std::isfinite(highString.renderOneSample()), "high-register output must remain finite");
        observedHighContact = observedHighContact || highString.lastHammerForceNewtons() > 0.0;
    }
    require(observedHighContact, "coarse high-register grid must still receive hammer contact force");

    string.strike(1.5);
    for (int i = 0; i < 1000; ++i)
        (void) string.renderOneSample();
    string.release();
    for (int i = 0; i < 10000; ++i)
        require(std::isfinite(string.renderOneSample()), "released string output must remain finite");

    std::cout << "StiffString tests passed; peak bridge-velocity proxy = " << peak << '\n';
    return 0;
}
