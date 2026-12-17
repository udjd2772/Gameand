#pragma once
#include "OrthotropicPlateMesh.h"
#include <algorithm>
#include <cmath>
#include <cstddef>
#include <limits>
#include <vector>

namespace gameand::physics
{
// Exact homogeneous Dirichlet reduction of both matrices in Kx=lambda*M*x.
// No penalty terms or artificial diagonal entries are introduced. This API
// does not decide which support condition is physically correct for a piano.
struct SparsePlateConstraintReduction
{
    std::vector<std::size_t> freeDofIndices;

    bool apply(const SparsePlateMatrixCsr& stiffness,
        const SparsePlateMatrixCsr& mass,
        const std::vector<std::size_t>& fixedDofIndices,
        SparsePlateMatrixCsr& reducedStiffness,
        SparsePlateMatrixCsr& reducedMass)
    {
        reducedStiffness = {};
        reducedMass = {};
        freeDofIndices.clear();
        if (!valid(stiffness) || !valid(mass)
            || stiffness.dimension != mass.dimension)
            return false;

        auto fixed = fixedDofIndices;
        std::sort(fixed.begin(), fixed.end());
        fixed.erase(std::unique(fixed.begin(), fixed.end()), fixed.end());
        if (!fixed.empty() && fixed.back() >= stiffness.dimension)
            return false;

        std::vector<std::size_t> oldToNew(stiffness.dimension,
            std::numeric_limits<std::size_t>::max());
        freeDofIndices.reserve(stiffness.dimension - fixed.size());
        std::size_t fixedCursor = 0;
        for (std::size_t old = 0; old < stiffness.dimension; ++old)
        {
            if (fixedCursor < fixed.size() && fixed[fixedCursor] == old)
            {
                ++fixedCursor;
                continue;
            }
            oldToNew[old] = freeDofIndices.size();
            freeDofIndices.push_back(old);
        }

        if (!reduceOne(stiffness, oldToNew, freeDofIndices,
                reducedStiffness)
            || !reduceOne(mass, oldToNew, freeDofIndices, reducedMass))
        {
            reducedStiffness = {};
            reducedMass = {};
            freeDofIndices.clear();
            return false;
        }
        return true;
    }

private:
    static bool valid(const SparsePlateMatrixCsr& a)
    {
        if (a.rowOffsets.size() != a.dimension + 1
            || a.columnIndices.size() != a.values.size()
            || a.rowOffsets.empty() || a.rowOffsets.front() != 0
            || a.rowOffsets.back() != a.values.size())
            return false;
        for (std::size_t row = 0; row < a.dimension; ++row)
        {
            if (a.rowOffsets[row] > a.rowOffsets[row + 1])
                return false;
            std::size_t previous = 0;
            bool first = true;
            for (std::size_t p = a.rowOffsets[row]; p < a.rowOffsets[row + 1]; ++p)
            {
                const auto col = a.columnIndices[p];
                if (col >= a.dimension || !std::isfinite(a.values[p])
                    || (!first && col <= previous))
                    return false;
                previous = col;
                first = false;
            }
        }
        return true;
    }

    static bool reduceOne(const SparsePlateMatrixCsr& source,
        const std::vector<std::size_t>& oldToNew,
        const std::vector<std::size_t>& freeDofs,
        SparsePlateMatrixCsr& destination)
    {
        destination = {};
        destination.dimension = freeDofs.size();
        destination.rowOffsets.assign(freeDofs.size() + 1, 0);
        for (std::size_t newRow = 0; newRow < freeDofs.size(); ++newRow)
        {
            const auto oldRow = freeDofs[newRow];
            for (std::size_t p = source.rowOffsets[oldRow];
                p < source.rowOffsets[oldRow + 1]; ++p)
            {
                const auto newCol = oldToNew[source.columnIndices[p]];
                if (newCol == std::numeric_limits<std::size_t>::max())
                    continue;
                destination.columnIndices.push_back(newCol);
                destination.values.push_back(source.values[p]);
            }
            destination.rowOffsets[newRow + 1] = destination.values.size();
        }
        return true;
    }
};
} // namespace gameand::physics
