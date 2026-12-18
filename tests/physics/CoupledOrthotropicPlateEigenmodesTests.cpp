#include "CoupledOrthotropicPlateEigenmodes.h"
#include "OrthotropicPlateMaterial.h"

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <iostream>
#include <vector>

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
    OrthotropicPlateMaterial spruce {
        15.8e9, 0.85e9, 0.84e9, 0.3, 0.01
    };
    OrthotropicPlateBendingRigidity principal {};
    require(spruce.calculateBendingRigidity(principal),
        "spruce bending tensor must be physically admissible");

    OrthotropicPlateBendingRigidity rotated {};
    constexpr double grainAngle = 0.23;
    require(principal.rotated(grainAngle, rotated),
        "rotated orthotropic tensor must remain positive definite");
    require(std::abs(rotated.d16NewtonMetres) > 1.0e-6
            && std::abs(rotated.d26NewtonMetres) > 1.0e-6,
        "off-axis grain must retain D16 and D26 coupling terms");

    CoupledOrthotropicPlateEigenmodes::Parameters p;
    p.elementsX = 4;
    p.elementsY = 4;
    p.lengthXMetres = 1.70;
    p.lengthYMetres = 1.30;
    p.arealDensityKgPerSquareMetre = 7.0;
    p.bendingRigidity = principal;
    p.elementMaterialAnglesRadians.assign(16, grainAngle);
    p.eigen.modeCount = 6;
    p.eigen.maximumIterations = 36;
    p.eigen.maximumMassSolveIterations = 600;
    p.eigen.eigenTolerance = 1.0e-9;
    p.eigen.massSolveTolerance = 1.0e-11;

    require(CoupledOrthotropicPlateEigenmodes::makeClampedPerimeterDofs(
                p.elementsX, p.elementsY, p.fixedDofIndices),
        "clamped perimeter must produce a valid fixed-DOF set");

    // A physical rib contributes both stiffness and mass to the same global
    // generalized eigenproblem; it is not applied as a post-solve frequency
    // correction.
    p.ribs.push_back({
        OrthotropicPlateRibAssembly::Axis::x, 2,
        10.0e9, 2.0e-8, 2.0e-4, 450.0
    });

    CoupledOrthotropicPlateEigenmodes::Result result;
    require(CoupledOrthotropicPlateEigenmodes::solve(p, result),
        "coupled 2D plate model must solve its generalized eigenproblem");
    require(result.fullDimension == 100 && result.freeDimension == 36,
        "full and constrained mesh dimensions must be preserved");
    require(result.frequenciesHz.size() == p.eigen.modeCount
            && result.eigenvaluesPerSecondSquared.size() == p.eigen.modeCount
            && result.residualBounds.size() == p.eigen.modeCount,
        "all requested eigenpairs and residual bounds must be returned");
    require(result.fullEigenvectors.size()
                == result.fullDimension * p.eigen.modeCount,
        "eigenvectors must be restored to full mesh coordinates");

    for (std::size_t mode = 0; mode < p.eigen.modeCount; ++mode)
    {
        require(std::isfinite(result.frequenciesHz[mode])
                && result.frequenciesHz[mode] > 0.0
                && std::isfinite(result.residualBounds[mode]),
            "frequency and eigensolver residual must be finite");
        if (mode != 0)
            require(result.frequenciesHz[mode] > result.frequenciesHz[mode - 1],
                "eigenfrequencies must be strictly ascending");
    }

    std::vector<bool> isFree(result.fullDimension, false);
    for (const auto dof : result.freeDofIndices)
    {
        require(dof < result.fullDimension,
            "reduced DOF map must reference the full mesh");
        isFree[dof] = true;
    }
    for (std::size_t dof = 0; dof < result.fullDimension; ++dof)
        if (!isFree[dof])
            for (std::size_t mode = 0; mode < p.eigen.modeCount; ++mode)
                require(result.fullEigenvectors[dof * p.eigen.modeCount + mode] == 0.0,
                    "constrained perimeter DOFs must remain exactly zero");

    double interpolatedCentre = 0.0;
    require(CoupledOrthotropicPlateEigenmodes::evaluateTransverseDisplacement(
                p, result, 0, 0.5, 0.5, interpolatedCentre)
            && std::isfinite(interpolatedCentre),
        "Hermite interpolation must evaluate the coupled mode at an interior point");
    const auto centreWIndex = ((2U + 5U * 2U) * 4U) * p.eigen.modeCount;
    require(std::abs(interpolatedCentre - result.fullEigenvectors[centreWIndex]) < 1.0e-12,
        "Hermite interpolation at a mesh node must reproduce its transverse DOF");
    double clampedEdgeDisplacement = 1.0;
    require(CoupledOrthotropicPlateEigenmodes::evaluateTransverseDisplacement(
                p, result, 0, 0.0, 0.5, clampedEdgeDisplacement)
            && clampedEdgeDisplacement == 0.0,
        "clamped-edge interpolation must preserve zero transverse displacement");
    require(!CoupledOrthotropicPlateEigenmodes::evaluateTransverseDisplacement(
                p, result, 0, -0.01, 0.5, clampedEdgeDisplacement),
        "Hermite interpolation must reject coordinates outside the physical plate");

    double largestInteriorAmplitude = 0.0;
    for (const auto dof : result.freeDofIndices)
        for (std::size_t mode = 0; mode < p.eigen.modeCount; ++mode)
            largestInteriorAmplitude = std::max(largestInteriorAmplitude,
                std::abs(result.fullEigenvectors[dof * p.eigen.modeCount + mode]));
    require(largestInteriorAmplitude > 0.0,
        "coupled eigenvectors must contain nonzero interior plate motion");

    CoupledOrthotropicPlateEigenmodes::Result rejected;
    auto invalid = p;
    // Keep the clamped perimeter: this mesh has exactly 36 free DOFs.
    // Requesting 37 modes must therefore be rejected by the model builder.
    invalid.eigen.modeCount = 37;
    require(!CoupledOrthotropicPlateEigenmodes::solve(invalid, rejected),
        "model must reject an eigenpair request larger than the free dimension");
    require(rejected.frequenciesHz.empty(),
        "failed model solve must not expose partial eigenpairs");

    std::cout << "coupled 2D orthotropic plate eigenmodes: PASS; "
              << "modes=" << result.frequenciesHz.size()
              << ", free-dofs=" << result.freeDimension
              << ", first-Hz=" << result.frequenciesHz.front() << '\n';
    return 0;
}
