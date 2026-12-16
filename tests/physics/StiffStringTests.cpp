#include "StiffString.h"

#include <algorithm>
#include <array>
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

double normalizedAutocorrelation(const std::array<double, 48000>& signal,
                                 std::size_t begin, std::size_t count, std::size_t lag)
{
    double cross = 0.0;
    double leftEnergy = 0.0;
    double rightEnergy = 0.0;
    for (std::size_t i = begin; i < begin + count; ++i)
    {
        const auto a = signal[i];
        const auto b = signal[i + lag];
        cross += a * b;
        leftEnergy += a * a;
        rightEnergy += b * b;
    }
    const auto denominator = std::sqrt(leftEnergy * rightEnergy);
    return denominator > 1.0e-30 ? cross / denominator : 0.0;
}

void validateRegister(double lengthMetres, double targetHz)
{
    constexpr double sampleRate = 48000.0;
    constexpr double pi = 3.14159265358979323846;
    StiffString model;
    StiffString::Parameters p;
    p.lengthMetres = lengthMetres;
    const auto waveNumber = pi / lengthMetres;
    const auto omega = 2.0 * pi * targetHz;
    const auto k2 = waveNumber * waveNumber;
    p.tensionNewtons = (omega * omega * p.linearDensityKgPerMetre
        - p.bendingStiffnessNm2 * k2 * k2) / k2;
    require(p.tensionNewtons > 0.0, "register test must produce positive string tension");
    require(model.prepare(sampleRate, p), "non-unit string length must prepare successfully");
    model.strike(2.0);

    std::array<double, 48000> samples {};
    for (auto& sample : samples)
    {
        sample = model.renderOneSample();
        require(std::isfinite(sample), "multi-register output must remain finite");
    }

    const auto expectedLag = static_cast<std::size_t>(std::llround(sampleRate / targetHz));
    double best = -1.0;
    std::size_t bestLag = expectedLag;
    for (std::size_t lag = expectedLag > 5 ? expectedLag - 5 : 1;
         lag <= expectedLag + 5; ++lag)
    {
        const auto correlation = normalizedAutocorrelation(samples, 5000, 12000, lag);
        if (correlation > best)
        {
            best = correlation;
            bestLag = lag;
        }
    }
    const auto measuredHz = sampleRate / static_cast<double>(bestLag);
    require(best > 0.65, "non-unit string must ring periodically");
    require(std::abs(measuredHz - targetHz) / targetHz < 0.03,
            "non-unit string fundamental must match its analytical target");
}
}

int main()
{
    StiffString string;
    StiffString::Parameters p;
    require(string.prepare(48000.0, p), "default string parameters must be stable at 48 kHz");
    require(string.stabilityMargin() > 0.0, "stability margin must be positive");

    string.strike(2.0);
    std::array<double, 48000> signal {};
    double peak = 0.0;
    double energy = 0.0;
    bool observedContact = false;
    for (std::size_t i = 0; i < signal.size(); ++i)
    {
        signal[i] = string.renderOneSample();
        require(std::isfinite(signal[i]), "solver output must remain finite");
        peak = std::max(peak, std::abs(signal[i]));
        energy += signal[i] * signal[i];
        observedContact = observedContact || string.lastHammerForceNewtons() > 0.0;
    }
    require(observedContact, "hammer must transfer force to the string");

    // Verify that the signed rate-dependent felt term is active rather than
    // silently behaving like the old compression-only dashpot.
    StiffString elasticOnly;
    StiffString rateDependent;
    auto elasticParameters = p;
    elasticParameters.feltRelaxationSeconds = 0.0;
    auto rateParameters = p;
    rateParameters.feltRelaxationSeconds = 0.00025;
    require(elasticOnly.prepare(48000.0, elasticParameters),
            "elastic-only hammer reference must prepare");
    require(rateDependent.prepare(48000.0, rateParameters),
            "rate-dependent hammer must prepare");
    elasticOnly.strike(2.0);
    rateDependent.strike(2.0);
    double elasticImpulse = 0.0;
    double rateDependentImpulse = 0.0;
    double elasticPeakForce = 0.0;
    double rateDependentPeakForce = 0.0;
    for (int i = 0; i < 2400; ++i)
    {
        (void) elasticOnly.renderOneSample();
        (void) rateDependent.renderOneSample();
        const auto elasticForce = elasticOnly.lastHammerForceNewtons();
        const auto rateForce = rateDependent.lastHammerForceNewtons();
        require(std::isfinite(elasticForce) && std::isfinite(rateForce),
                "hammer contact forces must remain finite");
        elasticImpulse += elasticForce / 48000.0;
        rateDependentImpulse += rateForce / 48000.0;
        elasticPeakForce = std::max(elasticPeakForce, elasticForce);
        rateDependentPeakForce = std::max(rateDependentPeakForce, rateForce);
    }
    require(elasticImpulse > 0.0 && rateDependentImpulse > 0.0,
            "both hammer models must transfer positive impulse");
    require(std::abs(rateDependentImpulse - elasticImpulse) > 1.0e-8
            || std::abs(rateDependentPeakForce - elasticPeakForce) > 1.0e-5,
            "rate-dependent felt parameter must measurably alter contact dynamics");

    require(peak > 1.0e-8, "a strike must produce a non-zero string response");
    require(peak < 100.0, "string velocity must remain in a physically bounded range");

    // A real struck string must ring periodically at its calculated modal
    // frequencies. Finite output alone is not evidence of a valid string tone.
    constexpr double pi = 3.14159265358979323846;
    const auto k = pi / p.lengthMetres;
    const auto expectedFundamental = std::sqrt((p.tensionNewtons * k * k
        + p.bendingStiffnessNm2 * k * k * k * k) / p.linearDensityKgPerMetre) / (2.0 * pi);
    const auto expectedLag = static_cast<std::size_t>(std::llround(48000.0 / expectedFundamental));
    double bestPeriodicity = -1.0;
    std::size_t bestLag = expectedLag;
    for (std::size_t lag = expectedLag > 4 ? expectedLag - 4 : 1;
         lag <= expectedLag + 4; ++lag)
    {
        const auto correlation = normalizedAutocorrelation(signal, 5000, 12000, lag);
        if (correlation > bestPeriodicity)
        {
            bestPeriodicity = correlation;
            bestLag = lag;
        }
    }
    require(bestPeriodicity > 0.70,
            "struck-string output must be periodic near its analytical fundamental");
    const auto measuredFundamental = 48000.0 / static_cast<double>(bestLag);
    require(std::abs(measuredFundamental - expectedFundamental) / expectedFundamental < 0.025,
            "measured string period must agree with stiff-string modal frequency");
    std::cout << "String tone diagnostic: f1=" << expectedFundamental
              << " Hz, measured=" << measuredFundamental
              << " Hz, periodicity=" << bestPeriodicity
              << ", peak velocity=" << peak
              << ", RMS=" << std::sqrt(energy / static_cast<double>(signal.size())) << '\n';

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
    invalid.feltRelaxationSeconds = std::numeric_limits<double>::infinity();
    require(!string.prepare(48000.0, invalid), "infinite hammer relaxation time must be rejected");
    invalid = p;
    invalid.sigma1MetresSquaredPerSecond = -1.0;
    require(!string.prepare(48000.0, invalid), "negative frequency-dependent loss must be rejected");

    // Exercise different speaking lengths and registers. The first test above
    // alone used a 1 m string and could hide coordinate/grid scaling defects.
    validateRegister(0.62, 110.0);
    validateRegister(1.18, 55.0);
    validateRegister(0.34, 220.0);

    StiffString highString;
    StiffString::Parameters high = p;
    high.lengthMetres = 0.18;
    const auto highFrequency = 12543.85;
    const auto highWaveNumber = pi / high.lengthMetres;
    const auto omega = 2.0 * pi * highFrequency;
    const auto highWaveNumberSquared = highWaveNumber * highWaveNumber;
    high.linearDensityKgPerMetre = (high.tensionNewtons * highWaveNumberSquared
        + high.bendingStiffnessNm2 * highWaveNumberSquared * highWaveNumberSquared) / (omega * omega);
    require(highString.prepare(48000.0, high), "high-register string must find a stable adaptive grid");
    require(highString.activeSpatialNodes() >= 3
            && highString.activeSpatialNodes() <= StiffString::nodeCount,
            "adaptive spatial node count must stay within fixed storage");
    require(highString.internalSubsteps() >= 1, "internal substep count must be valid");
    // The user-selectable 384 kHz ceiling must be accepted by this solver too.
    StiffString highRateString;
    require(highRateString.prepare(384000.0, high),
            "384 kHz high-register string configuration must prepare");
    highRateString.strike(4.0);
    for (int i = 0; i < 4096; ++i)
        require(std::isfinite(highRateString.renderOneSample()),
                "384 kHz high-register output must remain finite");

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

    std::cout << "StiffString validation tests passed.\n";
    return 0;
}
