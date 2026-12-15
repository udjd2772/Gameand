#include "ModalPiano.h"

#include <algorithm>
#include <array>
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
        std::cerr << "FAIL: " << message << '\\n';
        std::exit(1);
    }
}

double correlation(const std::array<double, 24000>& x, std::size_t start,
                   std::size_t count, std::size_t lag)
{
    double xy = 0.0, xx = 0.0, yy = 0.0;
    for (std::size_t i = start; i < start + count; ++i)
    {
        xy += x[i] * x[i + lag];
        xx += x[i] * x[i];
        yy += x[i + lag] * x[i + lag];
    }
    const auto denominator = std::sqrt(xx * yy);
    return denominator > 1.0e-30 ? xy / denominator : 0.0;
}
}

int main()
{
    constexpr double sr = 48000.0;
    ModalString string;
    ModalString::Parameters p;
    p.sampleRate = sr;
    p.lengthMetres = 1.18;
    p.fundamentalHz = 110.0;
    p.inharmonicity = 0.00035;
    p.tensionNewtons = 700.0;
    p.linearDensityKgPerMetre = 0.01;
    p.strikePosition = 0.137;
    p.hammerWidthMetres = 0.009;
    p.feltStiffnessNPerM15 = 500000.0;
    p.feltDampingNsPerM15 = 12.0;
    require(string.prepare(p), "modal string must prepare from physical parameters");
    require(std::abs(string.modalFrequency(0) - 110.0) < 1.0e-9,
            "fundamental mode must match the requested pitch");
    require(string.modalFrequency(1) > 220.0,
            "stiff-string inharmonicity must raise upper partials");

    string.strike(2.2);
    require(string.hammerContactActive(), "strike must start a hammer contact event");
    std::array<double, 24000> bridgeForce {};
    double peak = 0.0;
    for (auto& sample : bridgeForce)
    {
        sample = string.renderBridgeForce();
        require(std::isfinite(sample), "bridge force must remain finite");
        peak = std::max(peak, std::abs(sample));
    }
    require(!string.hammerContactActive(), "felt contact must end after rebound");
    require(string.hammerContactSamples() >= 10 && string.hammerContactSamples() < 1000,
            "felt contact must have a finite, physically bounded duration");
    require(string.maximumHammerCompressionMetres() > 0.0001
            && string.maximumHammerCompressionMetres() < 0.01,
            "hammer compression must remain within a plausible millimetre scale");
    require(peak > 1.0e-8, "nonlinear hammer contact must excite measurable bridge force");

    // Faster hammer motion should compress the nonlinear felt further.
    ModalString harderStrike;
    require(harderStrike.prepare(p), "second hammer test string must prepare");
    harderStrike.strike(3.5);
    for (int i = 0; i < 24000; ++i)
        (void) harderStrike.renderBridgeForce();
    require(harderStrike.maximumHammerCompressionMetres()
                > string.maximumHammerCompressionMetres(),
            "higher hammer velocity must increase felt compression");

    const auto expectedLag = static_cast<std::size_t>(std::llround(sr / p.fundamentalHz));
    double best = -1.0;
    std::size_t bestLag = expectedLag;
    for (std::size_t lag = expectedLag - 3; lag <= expectedLag + 3; ++lag)
    {
        const auto value = correlation(bridgeForce, 3000, 12000, lag);
        if (value > best)
        {
            best = value;
            bestLag = lag;
        }
    }
    require(best > 0.75, "bridge force must retain a periodic string fundamental");
    require(std::abs(sr / static_cast<double>(bestLag) - p.fundamentalHz)
                / p.fundamentalHz < 0.01,
            "measured bridge-force period must match the string fundamental");

    Soundboard board;
    require(board.prepare(sr), "shared soundboard modal bank must prepare");
    require(board.modalFrequency(0) > 40.0 && board.modalFrequency(0) < 70.0,
            "lowest soundboard mode must come from the plate eigenfrequency model");
    require(board.modalFrequency(11) > board.modalFrequency(0),
            "soundboard plate modes must increase in frequency");

    // The clamped Ritz basis must satisfy zero displacement at both board
    // edges, and the same spatial function is used by bridge drive, mobility
    // and Rayleigh radiation.
    const auto leftEdge = board.modeShapeAt(0, 0.0, 0.5);
    const auto rightEdge = board.modeShapeAt(0, 1.0, 0.5);
    const auto centreShape = board.modeShapeAt(0, 0.5, 0.5);
    require(std::abs(leftEdge) < 1.0e-10 && std::abs(rightEdge) < 1.0e-10,
            "clamped soundboard mode must have zero displacement at both x edges");
    const auto leftSlope = std::abs(board.modeShapeAt(0, 1.0e-4, 0.5)) / 1.0e-4;
    const auto rightSlope = std::abs(board.modeShapeAt(0, 1.0 - 1.0e-4, 0.5)) / 1.0e-4;
    require(leftSlope < 0.01 && rightSlope < 0.01,
            "clamped soundboard mode must have near-zero slope at both x edges");
    require(centreShape > 0.9,
            "peak-normalized first clamped mode must be present at the board centre");
    require(std::abs(board.modeShapeAt(0, 0.5, 0.0)) < 1.0e-10
            && std::abs(board.modeShapeAt(0, 0.5, 1.0)) < 1.0e-10,
            "clamped soundboard mode must have zero displacement at both y edges");
    const auto firstModeMobility = board.mobilityAt(0.5, 0.12, board.modalFrequency(0));
    require(firstModeMobility.conductanceSecondsPerKg > 0.0
            && std::isfinite(firstModeMobility.susceptanceSecondsPerKg),
            "driving-point mobility at a retained mode must be passive and finite");

    // The same bridge force at two different key positions must excite different
    // spatial mode mixtures; a position-independent bell bank cannot pass this.
    Soundboard bassPositionBoard, treblePositionBoard;
    require(bassPositionBoard.prepare(sr) && treblePositionBoard.prepare(sr),
            "spatial comparison soundboards must prepare");
    bassPositionBoard.addBridgeForce(100.0, 0.05);
    // Use a non-mirrored position: the plate model is symmetric, so x and
    // 1-x are physically equivalent for its odd spatial modes.
    treblePositionBoard.addBridgeForce(100.0, 0.70);
    double spatialDifference = 0.0;
    for (int i = 0; i < 6000; ++i)
    {
        const auto bassOut = bassPositionBoard.render();
        const auto trebleOut = treblePositionBoard.render();
        spatialDifference = std::max(spatialDifference, std::abs(bassOut - trebleOut));
    }
    require(spatialDifference > 1.0e-10,
            "bridge position must change the radiated soundboard modal mixture");
    double boardPeak = 0.0;
    for (const auto force : bridgeForce)
    {
        const auto out = board.render(force);
        require(std::isfinite(out), "soundboard radiation proxy must remain finite");
        boardPeak = std::max(boardPeak, std::abs(out));
    }
    require(boardPeak > 1.0e-12, "bridge force must excite soundboard modes");

    board.reset();
    for (int i = 0; i < 2048; ++i)
        require(std::abs(board.render(0.0)) < 1.0e-15,
                "reset soundboard must return to silence");

    ModalString invalid;
    p.inharmonicity = -0.1;
    require(!invalid.prepare(p), "negative inharmonicity must be rejected");
    p.inharmonicity = 0.00035;
    p.feltStiffnessNPerM15 = 0.0;
    require(!invalid.prepare(p), "non-positive felt stiffness must be rejected");

    std::cout << "Modal piano validation passed: f1=" << string.fundamentalHz()
              << " Hz, periodicity=" << best << ", contactSamples="
              << string.hammerContactSamples() << ", maxCompression="
              << string.maximumHammerCompressionMetres() << " m, bridge peak="
              << peak << ", soundboard peak=" << boardPeak << '\\n';
    return 0;
}
