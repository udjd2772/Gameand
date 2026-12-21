#pragma once

#include "OrthotropicPlateMesh.h"
#include <algorithm>
#include <cmath>
#include <cstddef>
#include <limits>
#include <numeric>
#include <string>
#include <utility>
#include <vector>

namespace gameand::physics
{
// Shift-invert generalized eigensolver for the lowest eigenpairs of
// K*x=lambda*M*x. It builds a K-orthonormal Krylov basis for K^{-1}M using
// an FP64 banded Cholesky factorization of K and a full Q^T M Q projection.
// Assembly, factorization and iteration are offline; never call from audio.
// Eigenvectors are returned row-major with one mode per column and are
// M-orthonormal. ResidualBounds are true Euclidean norms of K*x-lambda*M*x.
struct SparseGeneralizedEigenResult
{
    std::vector<double> eigenvalues;
    std::vector<double> eigenvectors;
    std::vector<double> residualBounds;
    std::string failureReason;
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
        // At least as wide as the largest expected eigenspace is needed to
        // retain every independent vector of a repeated eigenvalue. Callers
        // may select a narrower block to preserve Krylov expansion depth.
        // By default retain the full requested starting block. Large plate
        // callers may explicitly narrow it to trade initial rank for Krylov depth.
        std::size_t startingBlockSize = std::numeric_limits<std::size_t>::max();
        std::size_t maximumMassSolveIterations = 0; // legacy compatibility; unused by banded factorization
        double eigenTolerance = 1.0e-10;
        double massSolveTolerance = 1.0e-12; // legacy compatibility; no iterative inner solve
    };

    static bool solve(const SparsePlateMatrixCsr& stiffness,
        const SparsePlateMatrixCsr& mass, const Options& options,
        SparseGeneralizedEigenResult& result)
    {
        result = {};
        const auto fail = [&](const std::string& reason)
        {
            result = {};
            result.failureReason = reason;
            return false;
        };
        const auto n = stiffness.dimension;
        if (!valid(stiffness) || !valid(mass) || mass.dimension != n
            || n == 0 || options.modeCount == 0
            || options.modeCount > n
            || n > std::numeric_limits<std::size_t>::max() / options.modeCount
            || options.maximumIterations == 0
            || options.startingBlockSize == 0
            || !std::isfinite(options.eigenTolerance)
            || options.eigenTolerance <= 0.0
            || !std::isfinite(options.massSolveTolerance)
            || options.massSolveTolerance <= 0.0
            || options.massSolveTolerance >= 1.0)
            return fail("invalid sparse generalized-eigensolver input or options");

        // For K*x=lambda*M*x, the largest eigenvalues of K^{-1}M are
        // reciprocals of the smallest requested generalized eigenvalues.
        // Factor K once; the factor and all Krylov work remain off the
        // real-time audio thread.
        std::vector<double> stiffnessFactor;
        std::size_t halfBandwidth = 0;
        if (!factorSpdBanded(stiffness, stiffnessFactor, halfBandwidth))
            return fail("natural-order banded Cholesky factorization of stiffness matrix failed");

        const auto extraIterations = options.modeCount
            > std::numeric_limits<std::size_t>::max() - 8
            ? std::numeric_limits<std::size_t>::max() : options.modeCount + 8;
        const auto maximumBasis = std::min(n,
            std::max(extraIterations, options.maximumIterations));
        if (maximumBasis < options.modeCount
            || maximumBasis > std::numeric_limits<std::size_t>::max() / maximumBasis)
            return fail("Krylov basis capacity is invalid or smaller than the requested mode count");

        // K^{-1}M is self-adjoint in the K inner product. A single starting
        // vector can contain only one direction from an exactly repeated
        // eigenspace, regardless of how many times that eigenvalue occurs.
        // Start with a deterministic block at least as wide as the requested
        // spectrum, then expand every block vector through K^{-1}M. Each
        // accepted vector is fully reorthogonalized in the K inner product.
        std::vector<std::vector<double>> basis, stiffnessBasis, massBasis;
        std::string stageFailure;
        basis.reserve(maximumBasis);
        stiffnessBasis.reserve(maximumBasis);
        massBasis.reserve(maximumBasis);

        const auto appendKOrthonormalized = [&](std::vector<double> candidate,
            std::vector<double> candidateStiffness) -> bool
        {
            if (candidate.size() != n || candidateStiffness.size() != n)
            {
                stageFailure = "K-orthogonalization received a vector with the wrong dimension";
                return false;
            }
            for (int pass = 0; pass < 2; ++pass)
            {
                // Re-form K*v from the actual sparse matrix at each pass.
                // Updating K*v by subtracting stored K*q vectors alone can
                // accumulate solve/orthogonalization drift on ill-conditioned
                // refined plate systems.
                if (!stiffness.multiply(candidate, candidateStiffness))
                {
                    stageFailure = "stiffness multiplication failed during seed K-orthogonalization";
                    return false;
                }
                for (std::size_t column = 0; column < basis.size(); ++column)
                {
                    const auto projection = dot(basis[column], candidateStiffness);
                    if (!std::isfinite(projection))
                    {
                        stageFailure = "non-finite projection during seed K-orthogonalization";
                        return false;
                    }
                    axpy(candidate, -projection, basis[column]);
                    axpy(candidateStiffness, -projection, stiffnessBasis[column]);
                }
            }
            if (!stiffness.multiply(candidate, candidateStiffness))
            {
                stageFailure = "final stiffness multiplication failed during seed K-orthogonalization";
                return false;
            }

            // Bound cancellation using the absolute quadratic-form terms of
            // the original CSR matrix, including row-wise matvec rounding.
            const auto normSquared = dot(candidate, candidateStiffness);
            const auto roundoffBound = quadraticRoundoffBound(stiffness, candidate);
            if (!std::isfinite(normSquared) || !std::isfinite(roundoffBound))
            {
                stageFailure = "non-finite K-norm during seed K-orthogonalization";
                return false;
            }
            if (normSquared < -roundoffBound)
            {
                stageFailure = "materially negative K-norm during seed K-orthogonalization";
                return false;
            }
            if (normSquared <= roundoffBound)
                return true; // Numerically dependent after reorthogonalization.
            const auto norm = std::sqrt(normSquared);

            scale(candidate, 1.0 / norm);
            scale(candidateStiffness, 1.0 / norm);
            std::vector<double> candidateMass;
            if (!mass.multiply(candidate, candidateMass))
            {
                stageFailure = "mass-matrix multiplication failed during seed K-orthogonalization";
                return false;
            }
            basis.push_back(std::move(candidate));
            stiffnessBasis.push_back(std::move(candidateStiffness));
            massBasis.push_back(std::move(candidateMass));
            return true;
        };

        const auto seedCount = std::min({options.startingBlockSize,
            options.modeCount, n, maximumBasis});
        for (std::size_t seed = 0; seed < seedCount; ++seed)
        {
            std::vector<double> candidate(n, 0.0), candidateStiffness;
            const auto blockIndex = static_cast<double>(seed + 1);
            for (std::size_t row = 0; row < n; ++row)
            {
                const auto coordinate = static_cast<double>(row + 1);
                candidate[row] = std::sin(0.731 * coordinate * blockIndex)
                    + 0.5 * std::cos(0.317 * coordinate * (blockIndex + 1.0))
                    + (row == seed ? 0.1 : 0.0);
            }
            if (!stiffness.multiply(candidate, candidateStiffness))
                return fail("stiffness matrix multiplication failed for a deterministic starting vector");
            if (!appendKOrthonormalized(
                    std::move(candidate), std::move(candidateStiffness)))
                return fail(stageFailure.empty()
                    ? "deterministic starting block could not be K-orthonormalized"
                    : stageFailure);
        }
        // A narrow block is intentional for large sparse systems: its
        // independent seed vectors are expanded below by block Krylov steps.
        // Only an empty independent seed set prevents any expansion.
        if (basis.empty())
            return fail("deterministic starting block did not contain an independent direction");

        std::vector<double> z, r, kr;
        // Expand the block in breadth-first order. K*z=M*q is solved by the
        // banded Cholesky factors; the matching K*r image is updated alongside
        // r during two-pass reorthogonalization to avoid an inexact inner PCG.
        for (std::size_t cursor = 0;
             cursor < basis.size() && basis.size() < maximumBasis; ++cursor)
        {
            const auto& currentMass = massBasis[cursor];
            if (!solveBanded(
                    stiffnessFactor, n, halfBandwidth, currentMass, z))
                return fail("banded Cholesky solve failed while expanding the Krylov basis at cursor "
                    + std::to_string(cursor));

            r = z;
            for (int pass = 0; pass < 2; ++pass)
            {
                // Recompute K*r before each pass so the projection is based
                // on the actual operator, not only on the Cholesky RHS.
                if (!stiffness.multiply(r, kr))
                    return fail("stiffness multiplication failed during Krylov K-reorthogonalization");
                for (std::size_t column = 0; column < basis.size(); ++column)
                {
                    const auto projection = dot(basis[column], kr);
                    if (!std::isfinite(projection))
                        return fail("non-finite projection during Krylov K-reorthogonalization");
                    axpy(r, -projection, basis[column]);
                    axpy(kr, -projection, stiffnessBasis[column]);
                }
            }
            if (!stiffness.multiply(r, kr))
                return fail("final stiffness multiplication failed during Krylov K-reorthogonalization");

            const auto normSquared = dot(r, kr);
            const auto roundoffBound = quadraticRoundoffBound(stiffness, r);
            if (!std::isfinite(normSquared) || !std::isfinite(roundoffBound))
                return fail("non-finite K-norm during Krylov expansion");
            if (normSquared < -roundoffBound)
                return fail("materially negative K-norm during Krylov expansion; inspect factorization conditioning and reorthogonalization");
            if (normSquared <= roundoffBound)
                continue; // The next Krylov direction is numerically dependent.
            const auto nextNorm = std::sqrt(normSquared);

            scale(r, 1.0 / nextNorm);
            scale(kr, 1.0 / nextNorm);
            std::vector<double> nextMass;
            if (!mass.multiply(r, nextMass))
                return fail("mass-matrix multiplication failed during Krylov expansion");
            basis.push_back(std::move(r));
            stiffnessBasis.push_back(std::move(kr));
            massBasis.push_back(std::move(nextMass));
        }

        const auto subspaceDimension = basis.size();
        if (subspaceDimension < options.modeCount
            || subspaceDimension > std::numeric_limits<std::size_t>::max()
                / subspaceDimension)
            return fail("Krylov expansion ended before the requested subspace dimension was reached");

        // Exact symmetric Rayleigh-Ritz projection for K^{-1}M in the
        // K-orthonormal basis: H=Q^T M Q. Scale H before Jacobi rotations so
        // its convergence test is relative even when reciprocal eigenvalues
        // are much smaller than one.
        std::vector<double> projected(
            subspaceDimension * subspaceDimension, 0.0), rotations;
        double projectionScale = 0.0;
        for (std::size_t column = 0; column < subspaceDimension; ++column)
            for (std::size_t row = 0; row <= column; ++row)
            {
                const auto value = dot(basis[row], massBasis[column]);
                if (!std::isfinite(value))
                    return fail("non-finite entry in the projected symmetric Rayleigh-Ritz matrix");
                projected[row * subspaceDimension + column] = value;
                projected[column * subspaceDimension + row] = value;
                projectionScale = std::max(projectionScale, std::abs(value));
            }
        if (!std::isfinite(projectionScale) || projectionScale <= 0.0)
            return fail("projected Rayleigh-Ritz matrix has an invalid scale");
        for (auto& value : projected)
            value /= projectionScale;
        if (!diagonalize(projected, subspaceDimension, rotations,
                options.eigenTolerance))
            return fail("symmetric Jacobi diagonalization of the projected matrix did not converge");

        std::vector<std::size_t> order(subspaceDimension);
        std::iota(order.begin(), order.end(), std::size_t{0});
        std::sort(order.begin(), order.end(),
            [&](std::size_t a, std::size_t b)
            {
                return projected[a * subspaceDimension + a]
                    > projected[b * subspaceDimension + b];
            });

        result.dimension = n;
        result.iterations = subspaceDimension;
        result.eigenvalues.resize(options.modeCount);
        result.eigenvectors.assign(n * options.modeCount, 0.0);
        result.residualBounds.resize(options.modeCount, 0.0);
        std::vector<double> stiffnessProduct, massProduct;
        for (std::size_t mode = 0; mode < options.modeCount; ++mode)
        {
            const auto column = order[mode];
            const auto reciprocalEigenvalue =
                projected[column * subspaceDimension + column]
                    * projectionScale;
            if (!std::isfinite(reciprocalEigenvalue)
                || reciprocalEigenvalue <= 0.0)
            {
                return fail("projected reciprocal generalized eigenvalue is non-finite or non-positive");
            }
            const auto eigenvalue = 1.0 / reciprocalEigenvalue;
            if (!std::isfinite(eigenvalue) || eigenvalue <= 0.0)
            {
                return fail("recovered generalized eigenvalue is non-finite or non-positive");
            }
            result.eigenvalues[mode] = eigenvalue;

            // For a unit Ritz vector y, y^T(Q^T M Q)y=mu. Divide Q*y by
            // sqrt(mu) to return generalized eigenvectors with unit M norm.
            const auto normalization = 1.0 / std::sqrt(reciprocalEigenvalue);
            for (std::size_t row = 0; row < n; ++row)
                for (std::size_t j = 0; j < subspaceDimension; ++j)
                    result.eigenvectors[row * options.modeCount + mode]
                        += basis[j][row]
                            * rotations[j * subspaceDimension + column]
                            * normalization;

            std::vector<double> modeVector(n, 0.0);
            for (std::size_t row = 0; row < n; ++row)
                modeVector[row] = result.eigenvectors[
                    row * options.modeCount + mode];
            if (!stiffness.multiply(modeVector, stiffnessProduct)
                || !mass.multiply(modeVector, massProduct))
            {
                return fail("K/M multiplication failed while recomputing a true generalized residual");
            }
            double residualSquared = 0.0;
            for (std::size_t row = 0; row < n; ++row)
            {
                const auto residual = stiffnessProduct[row]
                    - eigenvalue * massProduct[row];
                residualSquared += residual * residual;
            }
            result.residualBounds[mode] = std::sqrt(residualSquared);
            if (!std::isfinite(result.residualBounds[mode]))
            {
                return fail("true generalized residual is non-finite");
            }
        }
        if (!finite(result.eigenvalues) || !finite(result.eigenvectors)
            || !finite(result.residualBounds))
            return fail("returned sparse eigenpairs contain non-finite values");
        return true;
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
        // Kahan accumulation reduces cancellation error in K-inner products.
        double value = 0.0;
        double correction = 0.0;
        for (std::size_t i = 0; i < a.size(); ++i)
        {
            const auto term = a[i] * b[i];
            const auto adjusted = term - correction;
            const auto next = value + adjusted;
            correction = (next - value) - adjusted;
            value = next;
        }
        return value;
    }

    static double quadraticRoundoffBound(const SparsePlateMatrixCsr& matrix,
        const std::vector<double>& x)
    {
        if (matrix.dimension != x.size())
            return std::numeric_limits<double>::infinity();

        // Sum |x_i| * sum_j |K_ij| |x_j|. Unlike |x_i (Kx)_i|,
        // this does not hide cancellation inside the sparse matrix-vector
        // product and therefore bounds both matvec and final dot-product error.
        double absoluteQuadraticScale = 0.0;
        double correction = 0.0;
        std::size_t maximumRowTerms = 0;
        for (std::size_t row = 0; row < matrix.dimension; ++row)
        {
            double rowScale = 0.0;
            const auto first = matrix.rowOffsets[row];
            const auto last = matrix.rowOffsets[row + 1];
            maximumRowTerms = std::max(maximumRowTerms, last - first);
            for (std::size_t entry = first; entry < last; ++entry)
            {
                const auto column = matrix.columnIndices[entry];
                rowScale += std::abs(matrix.values[entry]) * std::abs(x[column]);
                if (!std::isfinite(rowScale))
                    return std::numeric_limits<double>::infinity();
            }
            const auto term = std::abs(x[row]) * rowScale;
            const auto adjusted = term - correction;
            const auto next = absoluteQuadraticScale + adjusted;
            correction = (next - absoluteQuadraticScale) - adjusted;
            absoluteQuadraticScale = next;
            if (!std::isfinite(absoluteQuadraticScale))
                return std::numeric_limits<double>::infinity();
        }

        const auto operations = std::max(1.0,
            static_cast<double>(matrix.dimension + maximumRowTerms));
        return 8.0 * operations * std::numeric_limits<double>::epsilon()
            * absoluteQuadraticScale;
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
    // Compute a natural-order banded Cholesky factor of the symmetric
    // positive-definite CSR matrix. The bandwidth is measured from the actual
    // sparsity pattern; no mesh-specific bandwidth is assumed.
    static bool factorSpdBanded(const SparsePlateMatrixCsr& matrix,
        std::vector<double>& lower, std::size_t& halfBandwidth)
    {
        const auto n = matrix.dimension;
        halfBandwidth = 0;
        double diagonalScale = 0.0;
        for (std::size_t row = 0; row < n; ++row)
            for (std::size_t p = matrix.rowOffsets[row];
                 p < matrix.rowOffsets[row + 1]; ++p)
            {
                const auto column = matrix.columnIndices[p];
                if (column <= row)
                    halfBandwidth = std::max(halfBandwidth, row - column);
                if (column == row)
                    diagonalScale = std::max(diagonalScale,
                        std::abs(matrix.values[p]));
            }

        const auto stride = halfBandwidth + 1;
        if (stride == 0
            || n > std::numeric_limits<std::size_t>::max() / stride
            || !std::isfinite(diagonalScale) || diagonalScale <= 0.0)
            return false;
        lower.assign(n * stride, 0.0);
        for (std::size_t row = 0; row < n; ++row)
            for (std::size_t p = matrix.rowOffsets[row];
                 p < matrix.rowOffsets[row + 1]; ++p)
            {
                const auto column = matrix.columnIndices[p];
                if (column <= row)
                    lower[row * stride + (row - column)] = matrix.values[p];
            }

        const auto minimumPivot = 64.0
            * std::numeric_limits<double>::epsilon() * diagonalScale;
        for (std::size_t row = 0; row < n; ++row)
        {
            const auto first = row > halfBandwidth ? row - halfBandwidth : 0;
            for (std::size_t column = first; column <= row; ++column)
            {
                auto value = lower[row * stride + (row - column)];
                for (std::size_t k = first; k < column; ++k)
                    value -= lower[row * stride + (row - k)]
                        * lower[column * stride + (column - k)];
                if (!std::isfinite(value))
                    return false;
                if (row == column)
                {
                    if (value <= minimumPivot)
                        return false;
                    lower[row * stride] = std::sqrt(value);
                }
                else
                {
                    const auto pivot = lower[column * stride];
                    if (!std::isfinite(pivot) || pivot <= 0.0)
                        return false;
                    lower[row * stride + (row - column)] = value / pivot;
                }
            }
        }
        return finite(lower);
    }

    static bool solveBanded(const std::vector<double>& lower,
        std::size_t n, std::size_t halfBandwidth,
        const std::vector<double>& rightHandSide, std::vector<double>& solution)
    {
        const auto stride = halfBandwidth + 1;
        if (n == 0 || stride == 0
            || n > std::numeric_limits<std::size_t>::max() / stride
            || lower.size() != n * stride || rightHandSide.size() != n)
            return false;
        solution.assign(rightHandSide.begin(), rightHandSide.end());

        // Forward substitution: L*y=b.
        for (std::size_t row = 0; row < n; ++row)
        {
            const auto first = row > halfBandwidth ? row - halfBandwidth : 0;
            auto value = solution[row];
            for (std::size_t column = first; column < row; ++column)
                value -= lower[row * stride + (row - column)]
                    * solution[column];
            const auto diagonal = lower[row * stride];
            if (!std::isfinite(value) || !std::isfinite(diagonal)
                || diagonal <= 0.0)
                return false;
            solution[row] = value / diagonal;
        }

        // Back substitution: L^T*x=y.
        for (std::size_t reverse = 0; reverse < n; ++reverse)
        {
            const auto row = n - 1 - reverse;
            const auto last = halfBandwidth > n - 1 - row
                ? n - 1 : row + halfBandwidth;
            auto value = solution[row];
            for (std::size_t column = row + 1; column <= last; ++column)
                value -= lower[column * stride + (column - row)]
                    * solution[column];
            const auto diagonal = lower[row * stride];
            if (!std::isfinite(value) || !std::isfinite(diagonal)
                || diagonal <= 0.0)
                return false;
            solution[row] = value / diagonal;
            if (!std::isfinite(solution[row]))
                return false;
        }
        return finite(solution);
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
