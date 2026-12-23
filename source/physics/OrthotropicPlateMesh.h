#pragma once

#include "OrthotropicKirchhoffPlateElement.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <limits>
#include <utility>
#include <vector>

namespace gameand::physics
{
// Full symmetric CSR storage. Both triangles are retained so matrix-vector
// products are straightforward and deterministic. This is an offline model
// assembly type; it allocates and must never be used in the audio callback.
struct SparsePlateMatrixCsr
{
    std::size_t dimension = 0;
    std::vector<std::size_t> rowOffsets;
    std::vector<std::size_t> columnIndices;
    std::vector<double> values;

    std::size_t nonzeroCount() const noexcept { return values.size(); }

    bool multiply(const std::vector<double>& x,
        std::vector<double>& y) const
    {
        if (x.size() != dimension || rowOffsets.size() != dimension + 1
            || columnIndices.size() != values.size()
            || rowOffsets.back() != values.size())
            return false;
        y.assign(dimension, 0.0);
        for (std::size_t row = 0; row < dimension; ++row)
        {
            double sum = 0.0;
            for (std::size_t p = rowOffsets[row]; p < rowOffsets[row + 1]; ++p)
                sum += values[p] * x[columnIndices[p]];
            if (!std::isfinite(sum))
            {
                y.clear();
                return false;
            }
            y[row] = sum;
        }
        return true;
    }

    double coefficient(std::size_t row, std::size_t column) const noexcept
    {
        if (row >= dimension || column >= dimension
            || rowOffsets.size() != dimension + 1)
            return 0.0;
        const auto first = columnIndices.begin()
            + static_cast<std::ptrdiff_t>(rowOffsets[row]);
        const auto last = columnIndices.begin()
            + static_cast<std::ptrdiff_t>(rowOffsets[row + 1]);
        const auto found = std::lower_bound(first, last, column);
        if (found == last || *found != column)
            return 0.0;
        return values[static_cast<std::size_t>(found - columnIndices.begin())];
    }

private:
    struct Triplet
    {
        std::size_t row;
        std::size_t column;
        double value;
    };

    friend struct StructuredOrthotropicPlateMesh;
    friend struct OrthotropicPlateEdgeFoundation;
    friend struct OrthotropicPlateRibAssembly;
};

struct StructuredOrthotropicPlateMesh
{
    // Uniform rectangular mesh. Each node has [w, wx, wy, wxy] DOFs.
    // The material principal axes are aligned with global x/y.
    static bool assemble(std::size_t elementsX, std::size_t elementsY,
        double lengthXMetres, double lengthYMetres, double arealDensity,
        const OrthotropicPlateBendingRigidity& rigidity,
        SparsePlateMatrixCsr& stiffness, SparsePlateMatrixCsr& mass,
        const std::vector<double>& elementMaterialAnglesRadians = {},
        const std::vector<std::array<double, 3>>& elementMembraneResultants = {})
    {
        stiffness = {};
        mass = {};
        constexpr auto maxSize = std::numeric_limits<std::size_t>::max();
        if (elementsX == 0 || elementsY == 0
            || !std::isfinite(lengthXMetres) || !std::isfinite(lengthYMetres)
            || lengthXMetres <= 0.0 || lengthYMetres <= 0.0
            || elementsX == maxSize || elementsY == maxSize)
            return false;

        const auto nodesX = elementsX + 1;
        const auto nodesY = elementsY + 1;
        if (nodesX > maxSize / nodesY)
            return false;
        const auto nodeCount = nodesX * nodesY;
        if (nodeCount > maxSize / 4 || elementsX > maxSize / elementsY)
            return false;
        const auto dimension = nodeCount * 4;
        const auto elementCount = elementsX * elementsY;
        if ((!elementMaterialAnglesRadians.empty()
                && elementMaterialAnglesRadians.size() != elementCount)
            || (!elementMembraneResultants.empty()
                && elementMembraneResultants.size() != elementCount)
            || elementCount > maxSize / (16 * 16))
            return false;

        const auto dx = lengthXMetres / static_cast<double>(elementsX);
        const auto dy = lengthYMetres / static_cast<double>(elementsY);
        if (!std::isfinite(dx) || !std::isfinite(dy) || dx <= 0.0 || dy <= 0.0)
            return false;

        std::vector<SparsePlateMatrixCsr::Triplet> kEntries;
        std::vector<SparsePlateMatrixCsr::Triplet> mEntries;
        const auto reserveCount = elementCount * 16 * 16;
        kEntries.reserve(reserveCount);
        mEntries.reserve(reserveCount);

        for (std::size_t ey = 0; ey < elementsY; ++ey)
            for (std::size_t ex = 0; ex < elementsX; ++ex)
            {
                const auto elementIndex = ex + elementsX * ey;
                auto elementRigidity = rigidity;
                if (!elementMaterialAnglesRadians.empty()
                    && !rigidity.rotated(elementMaterialAnglesRadians[elementIndex],
                        elementRigidity))
                    return false;
                OrthotropicKirchhoffPlateElement::Matrix localK {}, localM {};
                if (!OrthotropicKirchhoffPlateElement::calculate(
                    dx, dy, arealDensity, elementRigidity, localK, localM))
                    return false;
                if (!elementMembraneResultants.empty())
                {
                    const auto& stress = elementMembraneResultants[elementIndex];
                    OrthotropicKirchhoffPlateElement::Matrix geometricK {};
                    if (!OrthotropicKirchhoffPlateElement::calculateGeometricStiffness(
                        dx, dy, stress[0], stress[1], stress[2], geometricK))
                        return false;
                    for (std::size_t i = 0; i < localK.size(); ++i)
                    {
                        localK[i] += geometricK[i];
                        if (!std::isfinite(localK[i]))
                            return false;
                    }
                }

                const std::size_t nodes[4] {
                    ex + nodesX * ey,
                    (ex + 1) + nodesX * ey,
                    ex + nodesX * (ey + 1),
                    (ex + 1) + nodesX * (ey + 1)
                };
                std::size_t dofs[16] {};
                for (std::size_t local = 0; local < 16; ++local)
                    dofs[local] = nodes[local / 4] * 4 + local % 4;

                for (std::size_t i = 0; i < 16; ++i)
                    for (std::size_t j = 0; j < 16; ++j)
                    {
                        const auto ki = localK[i * 16 + j];
                        const auto mi = localM[i * 16 + j];
                        if (ki != 0.0)
                            kEntries.push_back({dofs[i], dofs[j], ki});
                        if (mi != 0.0)
                            mEntries.push_back({dofs[i], dofs[j], mi});
                    }
            }

        if (!makeCsr(dimension, kEntries, stiffness)
            || !makeCsr(dimension, mEntries, mass))
        {
            stiffness = {};
            mass = {};
            return false;
        }
        return true;
    }

private:
    static bool makeCsr(std::size_t dimension,
        std::vector<SparsePlateMatrixCsr::Triplet>& entries,
        SparsePlateMatrixCsr& output)
    {
        using Triplet = SparsePlateMatrixCsr::Triplet;
        std::sort(entries.begin(), entries.end(),
            [](const Triplet& a, const Triplet& b)
            {
                return a.row < b.row
                    || (a.row == b.row && a.column < b.column);
            });

        output = {};
        output.dimension = dimension;
        output.rowOffsets.assign(dimension + 1, 0);
        for (std::size_t i = 0; i < entries.size();)
        {
            const auto row = entries[i].row;
            const auto column = entries[i].column;
            double sum = 0.0;
            do
            {
                sum += entries[i].value;
                ++i;
            }
            while (i < entries.size() && entries[i].row == row
                && entries[i].column == column);
            if (!std::isfinite(sum) || row >= dimension || column >= dimension)
            {
                output = {};
                return false;
            }
            if (sum != 0.0)
            {
                output.columnIndices.push_back(column);
                output.values.push_back(sum);
                ++output.rowOffsets[row + 1];
            }
        }
        for (std::size_t row = 0; row < dimension; ++row)
            output.rowOffsets[row + 1] += output.rowOffsets[row];
        return true;
    }
};
} // namespace gameand::physics
