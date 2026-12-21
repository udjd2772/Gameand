#pragma once

#include "OrthotropicPlateEdgeFoundation.h"
#include "OrthotropicPlateRibAssembly.h"
#include "GeneralizedSymmetricEigen.h"
#include "SparseGeneralizedSymmetricEigen.h"
#include "SparsePlateConstraints.h"
#include "SparsePlateMatrixOperations.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <limits>
#include <string>
#include <utility>
#include <vector>

namespace gameand::physics
{
// End-to-end offline modal analysis for a two-dimensional orthotropic
// Kirchhoff-Love plate. The mesh uses four C1 Hermite DOFs per node
// [w, wx, wy, wxy]; all bending cross-terms are retained by the element
// stiffness assembly. No separable-product or diagonal Ritz approximation
// is used by this model builder.
struct CoupledOrthotropicPlateEigenmodes
{
    struct Rib
    {
        OrthotropicPlateRibAssembly::Axis axis =
            OrthotropicPlateRibAssembly::Axis::x;
        std::size_t line = 0;
        double youngsModulusPa = 0.0;
        double secondMomentMetres4 = 0.0;
        double crossSectionAreaMetres2 = 0.0;
        double densityKgPerCubicMetre = 0.0;
    };

    struct Parameters
    {
        std::size_t elementsX = 0;
        std::size_t elementsY = 0;
        double lengthXMetres = 0.0;
        double lengthYMetres = 0.0;
        double arealDensityKgPerSquareMetre = 0.0;
        OrthotropicPlateBendingRigidity bendingRigidity {};
        std::vector<double> elementMaterialAnglesRadians;
        std::vector<std::array<double, 3>> elementMembraneResultants;
        OrthotropicPlateEdgeFoundation::BoundarySet edgeSupports {};
        std::vector<Rib> ribs;
        // Fixed DOFs are explicit because the physical rim/bridge boundary
        // condition must come from the instrument model, not an assumed
        // universal simply-supported or clamped edge.
        std::vector<std::size_t> fixedDofIndices;
        SparseGeneralizedSymmetricEigen::Options eigen {};
    };

    struct Result
    {
        std::size_t fullDimension = 0;
        std::size_t freeDimension = 0;
        std::vector<std::size_t> freeDofIndices;
        std::vector<double> eigenvaluesPerSecondSquared;
        std::vector<double> frequenciesHz;
        // Full-mesh row-major matrix: fullDimension rows, one mode per column.
        // Constrained DOFs are exactly zero; free entries are M-orthonormal.
        std::vector<double> fullEigenvectors;
        std::vector<double> residualBounds;
        std::string solverFailureReason;
        std::size_t iterations = 0;
    };

    static bool makeClampedPerimeterDofs(std::size_t elementsX,
        std::size_t elementsY, std::vector<std::size_t>& fixed) 
    {
        fixed.clear();
        if (elementsX == 0 || elementsY == 0
            || elementsX == std::numeric_limits<std::size_t>::max()
            || elementsY == std::numeric_limits<std::size_t>::max())
            return false;
        const auto nodesX = elementsX + 1;
        const auto nodesY = elementsY + 1;
        if (nodesX > std::numeric_limits<std::size_t>::max() / nodesY
            || nodesX * nodesY > std::numeric_limits<std::size_t>::max() / 4)
            return false;
        const auto dimension = nodesX * nodesY * 4;
        // Avoid a perimeter-size arithmetic overflow in reserve(); the
        // vector grows safely while the already-validated node indices are added.
        for (std::size_t y = 0; y < nodesY; ++y)
            for (std::size_t x = 0; x < nodesX; ++x)
                if (x == 0 || y == 0 || x == elementsX || y == elementsY)
                {
                    const auto base = (x + nodesX * y) * 4;
                    for (std::size_t dof = 0; dof < 4; ++dof)
                        fixed.push_back(base + dof);
                }
        std::sort(fixed.begin(), fixed.end());
        fixed.erase(std::unique(fixed.begin(), fixed.end()), fixed.end());
        return !fixed.empty() && fixed.back() < dimension;
    }

    // Evaluate the transverse displacement component of one full-mesh
    // eigenvector using the element's tensor-product cubic Hermite basis.
    // This is the spatial bridge from the offline 2-D eigenproblem to the
    // soundboard's point-force, mobility and acoustic-radiation operators.
    // Coordinates are normalized to the plate rectangle; out-of-domain
    // requests are rejected rather than silently clamped.
    static bool evaluateTransverseDisplacement(
        const Parameters& p, const Result& result, std::size_t mode,
        double normalizedX, double normalizedY, double& displacementMetres)
    {
        displacementMetres = 0.0;
        if (p.elementsX == 0 || p.elementsY == 0
            || !std::isfinite(normalizedX) || !std::isfinite(normalizedY)
            || normalizedX < 0.0 || normalizedX > 1.0
            || normalizedY < 0.0 || normalizedY > 1.0
            || mode >= p.eigen.modeCount
            || result.fullDimension != (p.elementsX + 1) * (p.elementsY + 1) * 4
            || result.frequenciesHz.size() != p.eigen.modeCount
            || result.fullEigenvectors.size()
                != result.fullDimension * p.eigen.modeCount)
            return false;

        const auto nodesX = p.elementsX + 1;
        const auto scaledX = normalizedX * static_cast<double>(p.elementsX);
        const auto scaledY = normalizedY * static_cast<double>(p.elementsY);
        const auto elementX = std::min(p.elementsX - 1,
            static_cast<std::size_t>(scaledX));
        const auto elementY = std::min(p.elementsY - 1,
            static_cast<std::size_t>(scaledY));
        const auto xi = scaledX - static_cast<double>(elementX);
        const auto eta = scaledY - static_cast<double>(elementY);
        const auto dx = p.lengthXMetres / static_cast<double>(p.elementsX);
        const auto dy = p.lengthYMetres / static_cast<double>(p.elementsY);

        const auto valueBasis = [](double t, std::size_t endpoint)
        {
            const auto t2 = t * t;
            const auto t3 = t2 * t;
            return endpoint == 0 ? 1.0 - 3.0 * t2 + 2.0 * t3
                                 : 3.0 * t2 - 2.0 * t3;
        };
        const auto derivativeBasis = [](double t, std::size_t endpoint)
        {
            const auto t2 = t * t;
            const auto t3 = t2 * t;
            return endpoint == 0 ? t - 2.0 * t2 + t3
                                 : -t2 + t3;
        };

        double value = 0.0;
        for (std::size_t cornerY = 0; cornerY < 2; ++cornerY)
            for (std::size_t cornerX = 0; cornerX < 2; ++cornerX)
            {
                const auto nodeX = elementX + cornerX;
                const auto nodeY = elementY + cornerY;
                const auto baseDof = (nodeX + nodesX * nodeY) * 4;
                const auto hx = valueBasis(xi, cornerX);
                const auto hy = valueBasis(eta, cornerY);
                const auto hdx = dx * derivativeBasis(xi, cornerX);
                const auto hdy = dy * derivativeBasis(eta, cornerY);
                const auto at = [&](std::size_t dof)
                {
                    return result.fullEigenvectors[
                        (baseDof + dof) * p.eigen.modeCount + mode];
                };
                value += at(0) * hx * hy
                    + at(1) * hdx * hy
                    + at(2) * hx * hdy
                    + at(3) * hdx * hdy;
            }
        if (!std::isfinite(value))
            return false;
        displacementMetres = value;
        return true;
    }

    struct PointEvaluation
    {
        double displacementMetres = 0.0;
        double slopeX = 0.0;
        double slopeY = 0.0;
    };

    // Evaluate displacement and physical-coordinate slopes from the same
    // C1 tensor-product Hermite field. The slopes are needed to construct
    // bridge-line coupling and to integrate plate surface velocity without
    // reverting to a separable beam basis.
    static bool evaluateTransversePoint(
        const Parameters& p, const Result& result, std::size_t mode,
        double normalizedX, double normalizedY, PointEvaluation& point)
    {
        point = {};
        if (p.elementsX == 0 || p.elementsY == 0
            || !std::isfinite(normalizedX) || !std::isfinite(normalizedY)
            || normalizedX < 0.0 || normalizedX > 1.0
            || normalizedY < 0.0 || normalizedY > 1.0
            || mode >= p.eigen.modeCount
            || result.fullDimension != (p.elementsX + 1) * (p.elementsY + 1) * 4
            || result.frequenciesHz.size() != p.eigen.modeCount
            || result.fullEigenvectors.size()
                != result.fullDimension * p.eigen.modeCount)
            return false;

        const auto nodesX = p.elementsX + 1;
        const auto scaledX = normalizedX * static_cast<double>(p.elementsX);
        const auto scaledY = normalizedY * static_cast<double>(p.elementsY);
        const auto elementX = std::min(p.elementsX - 1,
            static_cast<std::size_t>(scaledX));
        const auto elementY = std::min(p.elementsY - 1,
            static_cast<std::size_t>(scaledY));
        const auto xi = scaledX - static_cast<double>(elementX);
        const auto eta = scaledY - static_cast<double>(elementY);
        const auto dx = p.lengthXMetres / static_cast<double>(p.elementsX);
        const auto dy = p.lengthYMetres / static_cast<double>(p.elementsY);

        const auto valueBasis = [](double t, std::size_t endpoint)
        {
            const auto t2 = t * t;
            const auto t3 = t2 * t;
            return endpoint == 0 ? 1.0 - 3.0 * t2 + 2.0 * t3
                                 : 3.0 * t2 - 2.0 * t3;
        };
        const auto valueBasisDerivative = [](double t, std::size_t endpoint)
        {
            const auto t2 = t * t;
            return endpoint == 0 ? -6.0 * t + 6.0 * t2
                                 : 6.0 * t - 6.0 * t2;
        };
        const auto slopeBasis = [](double t, std::size_t endpoint)
        {
            const auto t2 = t * t;
            const auto t3 = t2 * t;
            return endpoint == 0 ? t - 2.0 * t2 + t3
                                 : -t2 + t3;
        };
        const auto slopeBasisDerivative = [](double t, std::size_t endpoint)
        {
            const auto t2 = t * t;
            return endpoint == 0 ? 1.0 - 4.0 * t + 3.0 * t2
                                 : -2.0 * t + 3.0 * t2;
        };

        for (std::size_t cornerY = 0; cornerY < 2; ++cornerY)
            for (std::size_t cornerX = 0; cornerX < 2; ++cornerX)
            {
                const auto base = (elementX + cornerX
                    + nodesX * (elementY + cornerY)) * 4;
                const auto hx = valueBasis(xi, cornerX);
                const auto hy = valueBasis(eta, cornerY);
                const auto gx = slopeBasis(xi, cornerX);
                const auto gy = slopeBasis(eta, cornerY);
                const auto dhx = valueBasisDerivative(xi, cornerX) / dx;
                const auto dhy = valueBasisDerivative(eta, cornerY) / dy;
                const auto dgx = slopeBasisDerivative(xi, cornerX);
                const auto dgy = slopeBasisDerivative(eta, cornerY);
                const auto at = [&](std::size_t dof)
                {
                    return result.fullEigenvectors[
                        (base + dof) * p.eigen.modeCount + mode];
                };
                const auto w = at(0);
                const auto wx = at(1);
                const auto wy = at(2);
                const auto wxy = at(3);
                point.displacementMetres += w * hx * hy
                    + wx * dx * gx * hy + wy * hx * dy * gy
                    + wxy * dx * gx * dy * gy;
                point.slopeX += w * dhx * hy + wx * dgx * hy
                    + wy * dhx * dy * gy + wxy * dgx * dy * gy;
                point.slopeY += w * hx * dhy + wx * dx * gx * dhy
                    + wy * hx * dgy + wxy * dx * gx * dgy;
            }

        return std::isfinite(point.displacementMetres)
            && std::isfinite(point.slopeX) && std::isfinite(point.slopeY);
    }

    static bool solve(const Parameters& p, Result& result)
    {
        result = {};
        if (p.elementsX == 0 || p.elementsY == 0
            || !std::isfinite(p.lengthXMetres)
            || !std::isfinite(p.lengthYMetres)
            || !std::isfinite(p.arealDensityKgPerSquareMetre)
            || p.lengthXMetres <= 0.0 || p.lengthYMetres <= 0.0
            || p.arealDensityKgPerSquareMetre <= 0.0
            || p.eigen.modeCount == 0)
            return false;

        SparsePlateMatrixCsr stiffness, mass;
        if (!StructuredOrthotropicPlateMesh::assemble(
                p.elementsX, p.elementsY, p.lengthXMetres, p.lengthYMetres,
                p.arealDensityKgPerSquareMetre, p.bendingRigidity,
                stiffness, mass, p.elementMaterialAnglesRadians,
                p.elementMembraneResultants))
            return false;

        const auto fullDimension = stiffness.dimension;
        if (!hasZeroSupport(p.edgeSupports))
        {
            SparsePlateMatrixCsr foundation;
            if (!OrthotropicPlateEdgeFoundation::assemble(
                    p.elementsX, p.elementsY, p.lengthXMetres,
                    p.lengthYMetres, p.edgeSupports, foundation))
                return false;
            SparsePlateMatrixCsr supported;
            if (!SparsePlateMatrixOperations::add(
                    stiffness, foundation, supported))
                return false;
            stiffness = std::move(supported);
        }

        for (const auto& rib : p.ribs)
            if (!OrthotropicPlateRibAssembly::addRibLine(
                    p.elementsX, p.elementsY, p.lengthXMetres,
                    p.lengthYMetres, rib.axis, rib.line,
                    rib.youngsModulusPa, rib.secondMomentMetres4,
                    rib.crossSectionAreaMetres2, rib.densityKgPerCubicMetre,
                    stiffness, mass))
                return false;

        SparsePlateConstraintReduction reduction;
        SparsePlateMatrixCsr reducedK, reducedM;
        if (!reduction.apply(stiffness, mass, p.fixedDofIndices,
                reducedK, reducedM)
            || reducedK.dimension == 0
            || p.eigen.modeCount > reducedK.dimension)
            return false;

        SparseGeneralizedEigenResult eigen;
        if (reducedK.dimension <= 512)
        {
            // The production plate has 140 free DOFs. Use the direct FP64
            // generalized symmetric solve at this size: the previous
            // preconditioned-CG Lanczos path approximated M^-1*K and then
            // retained only a tridiagonal projection after full M-reorthogonalization.
            // Inexact inner solves can leave non-neighbour projected terms;
            // discarding them can produce orthogonal modes with poor true K/M
            // residuals. The dense path is offline (never the audio callback).
            const auto dimension = reducedK.dimension;
            if (dimension > std::numeric_limits<std::size_t>::max() / dimension)
                return false;
            std::vector<double> denseStiffness(dimension * dimension, 0.0);
            std::vector<double> denseMass(dimension * dimension, 0.0);
            const auto expand = [dimension](const SparsePlateMatrixCsr& source,
                                            std::vector<double>& destination)
            {
                for (std::size_t row = 0; row < dimension; ++row)
                    for (std::size_t entry = source.rowOffsets[row];
                         entry < source.rowOffsets[row + 1]; ++entry)
                        destination[row * dimension + source.columnIndices[entry]]
                            = source.values[entry];
            };
            expand(reducedK, denseStiffness);
            expand(reducedM, denseMass);

            GeneralizedSymmetricEigenResult denseEigen;
            const auto jacobiTolerance = std::min(p.eigen.eigenTolerance, 1.0e-12);
            const auto jacobiSweeps = std::max<std::size_t>(
                80, p.eigen.maximumIterations);
            if (!solveGeneralizedSymmetricEigen(
                    denseStiffness, denseMass, dimension, denseEigen,
                    jacobiTolerance, jacobiSweeps)
                || denseEigen.eigenvalues.size() != dimension
                || denseEigen.eigenvectors.size() != dimension * dimension)
                return false;

            eigen.dimension = dimension;
            eigen.eigenvalues.assign(denseEigen.eigenvalues.begin(),
                denseEigen.eigenvalues.begin()
                    + static_cast<std::ptrdiff_t>(p.eigen.modeCount));
            eigen.eigenvectors.assign(dimension * p.eigen.modeCount, 0.0);
            eigen.residualBounds.assign(p.eigen.modeCount, 0.0);
            std::vector<double> modeVector(dimension), stiffnessProduct, massProduct;
            for (std::size_t mode = 0; mode < p.eigen.modeCount; ++mode)
            {
                for (std::size_t row = 0; row < dimension; ++row)
                {
                    const auto value = denseEigen.eigenvectors[row * dimension + mode];
                    eigen.eigenvectors[row * p.eigen.modeCount + mode] = value;
                    modeVector[row] = value;
                }
                if (!reducedK.multiply(modeVector, stiffnessProduct)
                    || !reducedM.multiply(modeVector, massProduct))
                    return false;
                double residualSquared = 0.0;
                for (std::size_t row = 0; row < dimension; ++row)
                {
                    const auto residual = stiffnessProduct[row]
                        - eigen.eigenvalues[mode] * massProduct[row];
                    residualSquared += residual * residual;
                }
                eigen.residualBounds[mode] = std::sqrt(residualSquared);
                if (!std::isfinite(eigen.residualBounds[mode]))
                    return false;
            }
        }
        else
        {
            // A full mode-count-sized block can exhaust the Krylov budget
            // before the low spectrum converges (48 seeds with a 128-vector
            // cap leave too few block expansions). The plate path uses a
            // four-vector start and at least ten basis vectors per requested
            // mode, bounded by the actual free dimension. This is offline.
            auto sparseOptions = p.eigen;
            sparseOptions.startingBlockSize =
                std::min<std::size_t>(sparseOptions.modeCount, 4);
            const auto basisForRequestedModes =
                sparseOptions.modeCount
                    > std::numeric_limits<std::size_t>::max() / 10
                ? std::numeric_limits<std::size_t>::max()
                : sparseOptions.modeCount * 10;
            sparseOptions.maximumIterations = std::min(reducedK.dimension,
                std::max(sparseOptions.maximumIterations,
                    basisForRequestedModes));
            if (!SparseGeneralizedSymmetricEigen::solve(
                    reducedK, reducedM, sparseOptions, eigen))
            {
                result.solverFailureReason = eigen.failureReason;
                return false;
            }
        }

        if (eigen.dimension != reducedK.dimension
            || eigen.eigenvalues.size() != p.eigen.modeCount
            || eigen.eigenvectors.size()
                != eigen.dimension * p.eigen.modeCount
            || eigen.residualBounds.size() != p.eigen.modeCount)
            return false;

        Result candidate;
        candidate.fullDimension = fullDimension;
        candidate.freeDimension = reduction.freeDofIndices.size();
        candidate.freeDofIndices = reduction.freeDofIndices;
        candidate.eigenvaluesPerSecondSquared = eigen.eigenvalues;
        candidate.residualBounds = eigen.residualBounds;
        candidate.iterations = eigen.iterations;
        candidate.frequenciesHz.resize(eigen.eigenvalues.size());
        candidate.fullEigenvectors.assign(
            fullDimension * p.eigen.modeCount, 0.0);
        for (std::size_t mode = 0; mode < p.eigen.modeCount; ++mode)
        {
            const auto lambda = eigen.eigenvalues[mode];
            if (!std::isfinite(lambda) || lambda <= 0.0)
                return false;
            candidate.frequenciesHz[mode] =
                std::sqrt(lambda) / (2.0 * 3.1415926535897932384626433832795);
            if (!std::isfinite(candidate.frequenciesHz[mode]))
                return false;
        }
        for (std::size_t reducedRow = 0;
             reducedRow < candidate.freeDimension; ++reducedRow)
        {
            const auto fullRow = candidate.freeDofIndices[reducedRow];
            for (std::size_t mode = 0; mode < p.eigen.modeCount; ++mode)
                candidate.fullEigenvectors[
                    fullRow * p.eigen.modeCount + mode] =
                    eigen.eigenvectors[
                        reducedRow * p.eigen.modeCount + mode];
        }
        result = std::move(candidate);
        return true;
    }

private:
    static bool hasZeroSupport(
        const OrthotropicPlateEdgeFoundation::BoundarySet& b) noexcept
    {
        const auto zero = [](const OrthotropicPlateEdgeSupport& e)
        {
            return e.transverseNPerSquareMetre == 0.0
                && e.rotationNewton == 0.0;
        };
        return zero(b.left) && zero(b.right)
            && zero(b.bottom) && zero(b.top);
    }
};
} // namespace gameand::physics
