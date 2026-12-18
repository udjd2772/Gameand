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

    // Validate the returned generalized eigenvectors against the same
    // assembled, rib-coupled K and M operators used by the physical model.
    SparsePlateMatrixCsr fullK, fullM;
    require(StructuredOrthotropicPlateMesh::assemble(
                p.elementsX, p.elementsY, p.lengthXMetres, p.lengthYMetres,
                p.arealDensityKgPerSquareMetre, p.bendingRigidity,
                fullK, fullM, p.elementMaterialAnglesRadians,
                p.elementMembraneResultants),
        "physical plate K/M operators must assemble for eigenpair validation");
    for (const auto& rib : p.ribs)
        require(OrthotropicPlateRibAssembly::addRibLine(
                    p.elementsX, p.elementsY, p.lengthXMetres, p.lengthYMetres,
                    rib.axis, rib.line, rib.youngsModulusPa,
                    rib.secondMomentMetres4, rib.crossSectionAreaMetres2,
                    rib.densityKgPerCubicMetre, fullK, fullM),
            "rib stiffness and mass must enter eigenpair validation");
    SparsePlateConstraintReduction reduction;
    SparsePlateMatrixCsr reducedK, reducedM;
    require(reduction.apply(fullK, fullM, p.fixedDofIndices, reducedK, reducedM),
        "eigenpair validation must use the exact constrained K/M system");

    std::vector<std::vector<double>> reducedModes(
        p.eigen.modeCount, std::vector<double>(result.freeDimension, 0.0));
    std::vector<double> massProduct, stiffnessProduct;
    for (std::size_t mode = 0; mode < p.eigen.modeCount; ++mode)
        for (std::size_t row = 0; row < result.freeDimension; ++row)
            reducedModes[mode][row] = result.fullEigenvectors[
                result.freeDofIndices[row] * p.eigen.modeCount + mode];

    for (std::size_t rowMode = 0; rowMode < p.eigen.modeCount; ++rowMode)
    {
        require(reducedM.multiply(reducedModes[rowMode], massProduct),
            "mass operator must accept each returned eigenvector");
        double massNorm = 0.0;
        for (std::size_t row = 0; row < result.freeDimension; ++row)
            massNorm += reducedModes[rowMode][row] * massProduct[row];
        require(std::abs(massNorm - 1.0) < 2.0e-7,
            "each coupled eigenvector must have unit generalized mass norm");

        for (std::size_t columnMode = 0; columnMode < p.eigen.modeCount; ++columnMode)
        {
            double product = 0.0;
            for (std::size_t row = 0; row < result.freeDimension; ++row)
                product += reducedModes[columnMode][row] * massProduct[row];
            if (rowMode != columnMode)
                require(std::abs(product) < 2.0e-7,
                    "distinct coupled eigenvectors must be mass-orthogonal");
        }

        require(reducedK.multiply(reducedModes[rowMode], stiffnessProduct)
                && reducedM.multiply(reducedModes[rowMode], massProduct),
            "stiffness and mass operators must evaluate modal residuals");
        double residualSquared = 0.0, stiffnessNormSquared = 0.0;
        double massNormSquared = 0.0;
        const auto lambda = result.eigenvaluesPerSecondSquared[rowMode];
        for (std::size_t row = 0; row < result.freeDimension; ++row)
        {
            const auto residual = stiffnessProduct[row] - lambda * massProduct[row];
            residualSquared += residual * residual;
            stiffnessNormSquared += stiffnessProduct[row] * stiffnessProduct[row];
            massNormSquared += (lambda * massProduct[row]) * (lambda * massProduct[row]);
        }
        const auto relativeResidual = std::sqrt(residualSquared)
            / std::max(1.0, std::sqrt(stiffnessNormSquared + massNormSquared));
        require(relativeResidual < 2.0e-6,
            "returned coupled eigenpair must satisfy the assembled K*phi=lambda*M*phi equation");
    }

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

    CoupledOrthotropicPlateEigenmodes::PointEvaluation centrePoint;
    require(CoupledOrthotropicPlateEigenmodes::evaluateTransversePoint(
                p, result, 0, 0.5, 0.5, centrePoint),
        "coupled plate point evaluation must return displacement and slopes");
    require(std::abs(centrePoint.displacementMetres - interpolatedCentre) < 1.0e-12,
        "point evaluation and displacement-only interpolation must agree");
    const auto centreSlopeXIndex = ((2U + 5U * 2U) * 4U + 1U) * p.eigen.modeCount;
    const auto centreSlopeYIndex = ((2U + 5U * 2U) * 4U + 2U) * p.eigen.modeCount;
    require(std::abs(centrePoint.slopeX - result.fullEigenvectors[centreSlopeXIndex]) < 1.0e-10
            && std::abs(centrePoint.slopeY - result.fullEigenvectors[centreSlopeYIndex]) < 1.0e-10,
        "point slopes at a mesh node must reproduce the nodal Hermite slope DOFs");

    constexpr double gradientStep = 1.0e-5;
    double left = 0.0, right = 0.0, lower = 0.0, upper = 0.0;
    require(CoupledOrthotropicPlateEigenmodes::evaluateTransverseDisplacement(
                p, result, 0, 0.5 - gradientStep, 0.5, left)
            && CoupledOrthotropicPlateEigenmodes::evaluateTransverseDisplacement(
                p, result, 0, 0.5 + gradientStep, 0.5, right)
            && CoupledOrthotropicPlateEigenmodes::evaluateTransverseDisplacement(
                p, result, 0, 0.5, 0.5 - gradientStep, lower)
            && CoupledOrthotropicPlateEigenmodes::evaluateTransverseDisplacement(
                p, result, 0, 0.5, 0.5 + gradientStep, upper),
        "finite-difference points for the Hermite gradient must be valid");
    const auto finiteDifferenceX = (right - left)
        / (2.0 * gradientStep * p.lengthXMetres);
    const auto finiteDifferenceY = (upper - lower)
        / (2.0 * gradientStep * p.lengthYMetres);
    require(std::abs(centrePoint.slopeX - finiteDifferenceX)
                < 2.0e-5 * std::max(1.0, std::abs(finiteDifferenceX))
            && std::abs(centrePoint.slopeY - finiteDifferenceY)
                < 2.0e-5 * std::max(1.0, std::abs(finiteDifferenceY)),
        "analytic physical-coordinate slopes must agree with finite differences");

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
