#pragma once

#include "OrthotropicPlateMesh.h"
#include <algorithm>
#include <cmath>
#include <cstddef>
#include <limits>
#include <numeric>
#include <vector>

namespace gameand::physics
{
// Matrix-free generalized Lanczos solver for the lowest eigenpairs of
// K*x=lambda*M*x. K and M are symmetric positive-definite CSR matrices.
// All assembly and iteration is offline; never call this from the audio thread.
// Eigenvectors are returned row-major with one mode per column and are
// M-orthonormal. Residual bounds are absolute in the transformed Lanczos space.
struct SparseGeneralizedEigenResult
{
    std::vector<double> eigenvalues;
    std::vector<double> eigenvectors;
    std::vector<double> residualBounds;
    std::size_t dimension = 0;
    std::size_t iterations = 0;
};

class SparseGeneralizedSymmetricEigen
{
public:
    struct Options
    {
        std::size_t modeCount = 32;
        std::size_t maximumIterations = 128;
        std::size_t maximumMassSolveIterations = 0; // zero selects 4*n
        double eigenTolerance = 1.0e-10;
        double massSolveTolerance = 1.0e-12;
    };

    static bool solve(const SparsePlateMatrixCsr& stiffness,
        const SparsePlateMatrixCsr& mass, const Options& options,
        SparseGeneralizedEigenResult& result)
    {
        result = {};
        const auto n = stiffness.dimension;
        if (!valid(stiffness) || !valid(mass) || mass.dimension != n
            || n == 0 || options.modeCount == 0
            || options.modeCount > n
            || n > std::numeric_limits<std::size_t>::max() / options.modeCount
            || options.maximumIterations == 0
            || !std::isfinite(options.eigenTolerance)
            || options.eigenTolerance <= 0.0
            || !std::isfinite(options.massSolveTolerance)
            || options.massSolveTolerance <= 0.0
            || options.massSolveTolerance >= 1.0)
            return false;

        const auto extraIterations = options.modeCount
            > std::numeric_limits<std::size_t>::max() - 8
            ? std::numeric_limits<std::size_t>::max() : options.modeCount + 8;
        const auto iterations = std::min(n,
            std::max(extraIterations, options.maximumIterations));
        if (iterations < options.modeCount
            || iterations > std::numeric_limits<std::size_t>::max() / iterations)
            return false;

        std::vector<double> q(n, 0.0), previous(n, 0.0), kq, z, mq, r, mr;
        // A deterministic, non-symmetric seed avoids privileging a mesh axis.
        for (std::size_t i = 0; i < n; ++i)
            q[i] = 1.0 + 0.37 * std::sin(0.731 * static_cast<double>(i + 1))
                + 0.19 * std::cos(0.317 * static_cast<double>(i + 1));
        if (!mass.multiply(q, mq))
            return false;
        const auto initialNormSquared = dot(q, mq);
        if (!std::isfinite(initialNormSquared) || initialNormSquared <= 0.0)
            return false;
        scale(q, 1.0 / std::sqrt(initialNormSquared));

        std::vector<std::vector<double>> basis;
        basis.reserve(iterations);
        std::vector<double> alpha, beta;
        alpha.reserve(iterations);
        beta.reserve(iterations);
        double betaPrevious = 0.0;
        double terminalBeta = 0.0;
        const auto massSolveLimit = options.maximumMassSolveIterations == 0
            ? (n > std::numeric_limits<std::size_t>::max() / 4
                ? std::numeric_limits<std::size_t>::max() : 4 * n)
            : options.maximumMassSolveIterations;

        for (std::size_t step = 0; step < iterations; ++step)
        {
            basis.push_back(q);
            if (!stiffness.multiply(q, kq)
                || !solveSpd(mass, kq, massSolveLimit,
                    options.massSolveTolerance, z))
                return false;

            const auto diagonal = dot(q, kq);
            if (!std::isfinite(diagonal))
                return false;
            alpha.push_back(diagonal);
            r = z;
            axpy(r, -diagonal, q);
            if (step != 0)
                axpy(r, -betaPrevious, previous);

            // Full M-inner-product reorthogonalization, twice, prevents ghost
            // copies of already converged eigenvalues in clustered spectra.
            for (int pass = 0; pass < 2; ++pass)
                for (const auto& v : basis)
                {
                    if (!mass.multiply(r, mr))
                        return false;
                    const auto projection = dot(v, mr);
                    if (!std::isfinite(projection))
                        return false;
                    axpy(r, -projection, v);
                }

            if (!mass.multiply(r, mr))
                return false;
            const auto normSquared = dot(r, mr);
            if (!std::isfinite(normSquared) || normSquared < -1.0e-13)
                return false;
            const auto nextBeta = std::sqrt(std::max(0.0, normSquared));
            if (step + 1 == iterations)
            {
                terminalBeta = nextBeta;
                beta.push_back(0.0);
                break;
            }
            if (nextBeta <= options.eigenTolerance
                    * std::max(1.0, std::abs(diagonal)))
            {
                beta.push_back(0.0);
                break;
            }
            beta.push_back(nextBeta);
            previous = q;
            q = r;
            scale(q, 1.0 / nextBeta);
            betaPrevious = nextBeta;
        }

        const auto m = alpha.size();
        if (m < options.modeCount)
            return false;
        std::vector<double> projected(m * m, 0.0), rotations;
        for (std::size_t i = 0; i < m; ++i)
        {
            projected[i * m + i] = alpha[i];
            if (i + 1 < m)
                projected[i * m + i + 1] =
                    projected[(i + 1) * m + i] = beta[i];
        }
        if (!diagonalize(projected, m, rotations, options.eigenTolerance))
            return false;

        std::vector<std::size_t> order(m);
        std::iota(order.begin(), order.end(), std::size_t{0});
        std::sort(order.begin(), order.end(), [&](std::size_t a, std::size_t b)
        {
            return projected[a * m + a] < projected[b * m + b];
        });

        result.dimension = n;
        result.iterations = m;
        result.eigenvalues.resize(options.modeCount);
        result.eigenvectors.assign(n * options.modeCount, 0.0);
        result.residualBounds.resize(options.modeCount, 0.0);
        for (std::size_t mode = 0; mode < options.modeCount; ++mode)
        {
            const auto column = order[mode];
            const auto eigenvalue = projected[column * m + column];
            if (!std::isfinite(eigenvalue) || eigenvalue <= 0.0)
            {
                result = {};
                return false;
            }
            result.eigenvalues[mode] = eigenvalue;
            result.residualBounds[mode] = std::abs(
                terminalBeta * rotations[(m - 1) * m + column]);
            for (std::size_t row = 0; row < n; ++row)
                for (std::size_t j = 0; j < m; ++j)
                    result.eigenvectors[row * options.modeCount + mode]
                        += basis[j][row] * rotations[j * m + column];
        }
        return finite(result.eigenvalues) && finite(result.eigenvectors)
            && finite(result.residualBounds);
    }

private:
    static bool finite(const std::vector<double>& x)
    {
        return std::all_of(x.begin(), x.end(),
            [](double v) { return std::isfinite(v); });
    }
    static double dot(const std::vector<double>& a,
        const std::vector<double>& b)
    {
        double value = 0.0;
        for (std::size_t i = 0; i < a.size(); ++i)
            value += a[i] * b[i];
        return value;
    }
    static void scale(std::vector<double>& x, double value)
    {
        for (auto& v : x) v *= value;
    }
    static void axpy(std::vector<double>& y, double a,
        const std::vector<double>& x)
    {
        for (std::size_t i = 0; i < y.size(); ++i) y[i] += a * x[i];
    }
    static bool valid(const SparsePlateMatrixCsr& a)
    {
        if (a.dimension == 0 || a.rowOffsets.size() != a.dimension + 1
            || a.columnIndices.size() != a.values.size()
            || a.rowOffsets.front() != 0
            || a.rowOffsets.back() != a.values.size())
            return false;
        double scale = 0.0;
        for (const auto value : a.values) scale = std::max(scale, std::abs(value));
        const auto symmetryTolerance = 1.0e-11 * std::max(1.0, scale);
        for (std::size_t row = 0; row < a.dimension; ++row)
        {
            if (a.rowOffsets[row] > a.rowOffsets[row + 1]
                || a.rowOffsets[row + 1] > a.values.size())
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
                if (std::abs(a.values[p] - a.coefficient(col, row))
                    > symmetryTolerance)
                    return false;
            }
        }
        return true;
    }
    static bool solveSpd(const SparsePlateMatrixCsr& a,
        const std::vector<double>& b, std::size_t maxIterations,
        double tolerance, std::vector<double>& x)
    {
        const auto n = a.dimension;
        x.assign(n, 0.0);
        std::vector<double> residual = b, z(n), direction(n), product;
        double rhsNormSquared = dot(b, b);
        if (!std::isfinite(rhsNormSquared))
            return false;
        if (rhsNormSquared == 0.0)
            return true;
        for (std::size_t i = 0; i < n; ++i)
        {
            double diagonal = 0.0;
            for (std::size_t p = a.rowOffsets[i]; p < a.rowOffsets[i + 1]; ++p)
                if (a.columnIndices[p] == i) diagonal = a.values[p];
            if (!std::isfinite(diagonal) || diagonal <= 0.0)
                return false;
            z[i] = residual[i] / diagonal;
        }
        direction = z;
        auto rz = dot(residual, z);
        const auto target = tolerance * tolerance * rhsNormSquared;
        for (std::size_t iteration = 0; iteration < maxIterations; ++iteration)
        {
            if (!a.multiply(direction, product))
                return false;
            const auto denominator = dot(direction, product);
            if (!std::isfinite(denominator) || denominator <= 0.0
                || !std::isfinite(rz) || rz <= 0.0)
                return false;
            const auto step = rz / denominator;
            axpy(x, step, direction);
            axpy(residual, -step, product);
            if (dot(residual, residual) <= target)
                return finite(x);
            for (std::size_t i = 0; i < n; ++i)
            {
                double diagonal = 0.0;
                for (std::size_t p = a.rowOffsets[i]; p < a.rowOffsets[i + 1]; ++p)
                    if (a.columnIndices[p] == i) diagonal = a.values[p];
                z[i] = residual[i] / diagonal;
            }
            const auto nextRz = dot(residual, z);
            if (!std::isfinite(nextRz) || nextRz <= 0.0)
                return false;
            const auto ratio = nextRz / rz;
            for (std::size_t i = 0; i < n; ++i)
                direction[i] = z[i] + ratio * direction[i];
            rz = nextRz;
        }
        return false;
    }
    static bool diagonalize(std::vector<double>& a, std::size_t n,
        std::vector<double>& v, double tolerance)
    {
        v.assign(n * n, 0.0);
        for (std::size_t i = 0; i < n; ++i) v[i * n + i] = 1.0;
        const auto sweeps = std::max<std::size_t>(32, 8 * n);
        for (std::size_t sweep = 0; sweep < sweeps; ++sweep)
        {
            double largest = 0.0, diagonal = 0.0;
            for (std::size_t p = 0; p < n; ++p)
            {
                diagonal = std::max(diagonal, std::abs(a[p * n + p]));
                for (std::size_t q = p + 1; q < n; ++q)
                    largest = std::max(largest, std::abs(a[p * n + q]));
            }
            if (largest <= tolerance * std::max(1.0, diagonal))
                return true;
            for (std::size_t p = 0; p < n; ++p)
                for (std::size_t q = p + 1; q < n; ++q)
                {
                    const auto apq = a[p * n + q];
                    const auto app = a[p * n + p], aqq = a[q * n + q];
                    if (std::abs(apq) <= tolerance
                        * std::max(1.0, std::max(std::abs(app), std::abs(aqq))))
                        continue;
                    const auto tau = (aqq - app) / (2.0 * apq);
                    const auto t = std::copysign(1.0, tau)
                        / (std::abs(tau) + std::hypot(1.0, tau));
                    const auto c = 1.0 / std::sqrt(1.0 + t * t), s = t * c;
                    a[p * n + p] = app - t * apq;
                    a[q * n + q] = aqq + t * apq;
                    a[p * n + q] = a[q * n + p] = 0.0;
                    for (std::size_t k = 0; k < n; ++k)
                    {
                        if (k != p && k != q)
                        {
                            const auto kp = a[k * n + p], kq = a[k * n + q];
                            a[k * n + p] = a[p * n + k] = c * kp - s * kq;
                            a[k * n + q] = a[q * n + k] = s * kp + c * kq;
                        }
                        const auto vp = v[k * n + p], vq = v[k * n + q];
                        v[k * n + p] = c * vp - s * vq;
                        v[k * n + q] = s * vp + c * vq;
                    }
                }
        }
        return false;
    }
};
} // namespace gameand::physics
