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

    std::cout << "StiffString tests passed; peak bridge-velocity proxy = " << peak << '\n';
    return 0;
}
