#pragma once
#include "OrthotropicPlateMesh.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <limits>
#include <vector>

namespace gameand::physics
{
// Distributed translational and rotational edge support. Values are per unit
// edge length: N/m^2 for transverse foundation stiffness and N for slope
// foundation stiffness in the corresponding Hermite edge coordinate.
struct OrthotropicPlateEdgeSupport
{
    double transverseNPerSquareMetre = 0.0;
    double rotationNewton = 0.0;
};

// Four independently parameterized boundaries. This avoids imposing a
// fictitious uniform rim condition on an asymmetric piano soundboard.
struct OrthotropicPlateEdgeFoundation
{
    struct BoundarySet
    {
        OrthotropicPlateEdgeSupport left, right, bottom, top;
    };

    static bool assemble(std::size_t nx, std::size_t ny, double lx, double ly,
        const BoundarySet& boundaries, SparsePlateMatrixCsr& out)
    {
        out = {};
        constexpr auto mx = std::numeric_limits<std::size_t>::max();
        if (!nx || !ny || nx == mx || ny == mx
            || !std::isfinite(lx) || !std::isfinite(ly)
            || lx <= 0.0 || ly <= 0.0 || nx > mx / ny
            || nx * ny > mx / 64)
            return false;
        const auto valid = [](const OrthotropicPlateEdgeSupport& edge)
        {
            return std::isfinite(edge.transverseNPerSquareMetre)
                && std::isfinite(edge.rotationNewton)
                && edge.transverseNPerSquareMetre >= 0.0
                && edge.rotationNewton >= 0.0;
        };
        if (!valid(boundaries.left) || !valid(boundaries.right)
            || !valid(boundaries.bottom) || !valid(boundaries.top))
            return false;

        const auto npx = nx + 1, npy = ny + 1;
        if (npx > mx / npy || npx * npy > mx / 4)
            return false;
        const auto dim = npx * npy * 4;
        const auto dx = lx / static_cast<double>(nx);
        const auto dy = ly / static_cast<double>(ny);
        if (!std::isfinite(dx) || !std::isfinite(dy) || dx <= 0.0 || dy <= 0.0)
            return false;

        std::vector<SparsePlateMatrixCsr::Triplet> entries;
        entries.reserve((2 * nx + 2 * ny) * 64);
        for (std::size_t x = 0; x < nx; ++x)
        {
            add(entries, dx, {x, x + 1}, true, boundaries.bottom);
            add(entries, dx, {x + npx * ny, x + 1 + npx * ny},
                true, boundaries.top);
        }
        for (std::size_t y = 0; y < ny; ++y)
        {
            add(entries, dy, {npx * y, npx * (y + 1)},
                false, boundaries.left);
            add(entries, dy, {nx + npx * y, nx + npx * (y + 1)},
                false, boundaries.right);
        }
        return makeCsr(dim, entries, out);
    }

    // Homogeneous-boundary convenience overload retained for existing callers.
    static bool assemble(std::size_t nx, std::size_t ny, double lx, double ly,
        double kw, double kr, SparsePlateMatrixCsr& out)
    {
        const OrthotropicPlateEdgeSupport edge{kw, kr};
        return assemble(nx, ny, lx, ly,
            BoundarySet{edge, edge, edge, edge}, out);
    }

private:
    static void add(std::vector<SparsePlateMatrixCsr::Triplet>& entries,
        double length, std::array<std::size_t, 2> nodes, bool horizontal,
        const OrthotropicPlateEdgeSupport& support)
    {
        constexpr std::array<double, 4> p{{
            .06943184420297371, .33000947820757187,
            .6699905217924281, .9305681557970262}};
        constexpr std::array<double, 4> w{{
            .1739274225687269, .3260725774312731,
            .3260725774312731, .1739274225687269}};
        const auto a = nodes[0] * 4, b = nodes[1] * 4;
        const std::array<std::size_t, 8> dof = horizontal
            ? std::array<std::size_t, 8>{{a, a+1, b, b+1, a+2, a+3, b+2, b+3}}
            : std::array<std::size_t, 8>{{a, a+2, b, b+2, a+1, a+3, b+1, b+3}};
        for (std::size_t g = 0; g < 4; ++g)
        {
            const auto t = p[g], t2 = t*t, t3 = t2*t;
            const std::array<double, 4> h{{
                1-3*t2+2*t3, length*(t-2*t2+t3),
                3*t2-2*t3, length*(-t2+t3)}};
            const auto weight = w[g] * length;
            for (std::size_t i = 0; i < 4; ++i)
                for (std::size_t j = 0; j < 4; ++j)
                {
                    const auto v = weight * h[i] * h[j];
                    if (support.transverseNPerSquareMetre != 0.0)
                        entries.push_back({dof[i], dof[j],
                            support.transverseNPerSquareMetre * v});
                    if (support.rotationNewton != 0.0)
                        entries.push_back({dof[i+4], dof[j+4],
                            support.rotationNewton * v});
                }
        }
    }

    static bool makeCsr(std::size_t dim,
        std::vector<SparsePlateMatrixCsr::Triplet>& entries,
        SparsePlateMatrixCsr& out)
    {
        using Triplet = SparsePlateMatrixCsr::Triplet;
        std::sort(entries.begin(), entries.end(),
            [](const Triplet& a, const Triplet& b)
            { return a.row < b.row || (a.row == b.row && a.column < b.column); });
        out = {};
        out.dimension = dim;
        out.rowOffsets.assign(dim + 1, 0);
        for (std::size_t i = 0; i < entries.size();)
        {
            const auto row = entries[i].row, column = entries[i].column;
            double sum = 0.0;
            do { sum += entries[i++].value; }
            while (i < entries.size() && entries[i].row == row
                && entries[i].column == column);
            if (row >= dim || column >= dim || !std::isfinite(sum))
            { out = {}; return false; }
            if (sum != 0.0)
            {
                out.columnIndices.push_back(column);
                out.values.push_back(sum);
                ++out.rowOffsets[row + 1];
            }
        }
        for (std::size_t row = 0; row < dim; ++row)
            out.rowOffsets[row + 1] += out.rowOffsets[row];
        return true;
    }
};
} // namespace gameand::physics
