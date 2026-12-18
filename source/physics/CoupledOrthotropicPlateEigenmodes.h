#pragma once

#include "OrthotropicPlateEdgeFoundation.h"
#include "OrthotropicPlateRibAssembly.h"
#include "SparseGeneralizedSymmetricEigen.h"
#include "SparsePlateConstraints.h"
#include "SparsePlateMatrixOperations.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <limits>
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
        if (!SparseGeneralizedSymmetricEigen::solve(
                reducedK, reducedM, p.eigen, eigen)
            || eigen.dimension != reducedK.dimension
            || eigen.eigenvalues.size() != p.eigen.modeCount
            || eigen.eigenvectors.size()
                != eigen.dimension * p.eigen.modeCount)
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
