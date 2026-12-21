#include "SparseGeneralizedSymmetricEigen.h"
#include "GeneralizedSymmetricEigen.h"
#include <algorithm>
#include <cmath>
#include <iostream>
#include <limits>
#include <vector>

using namespace gameand::physics;

static SparsePlateMatrixCsr denseToCsr(const std::vector<double>& values, std::size_t n)
{
    SparsePlateMatrixCsr a;
    a.dimension = n;
    a.rowOffsets.resize(n + 1);
    for (std::size_t row = 0; row < n; ++row)
    {
        a.rowOffsets[row] = a.values.size();
        for (std::size_t col = 0; col < n; ++col)
            if (values[row * n + col] != 0.0)
            {
                a.columnIndices.push_back(col);
                a.values.push_back(values[row * n + col]);
            }
    }
    a.rowOffsets[n] = a.values.size();
    return a;
}

static SparsePlateMatrixCsr diagonal(const std::vector<double>& values)
{
    SparsePlateMatrixCsr a;
    a.dimension = values.size();
    a.rowOffsets.resize(values.size() + 1);
    for (std::size_t i = 0; i < values.size(); ++i)
    {
        a.rowOffsets[i] = i;
        a.columnIndices.push_back(i);
        a.values.push_back(values[i]);
    }
    a.rowOffsets.back() = values.size();
    return a;
}

int main()
{
    // K=diag(2, 12, 36), M=diag(2, 3, 4): lambda={1,4,9}.
    const auto k = diagonal({2.0, 12.0, 36.0});
    const auto m = diagonal({2.0, 3.0, 4.0});
    SparseGeneralizedEigenResult result;
    SparseGeneralizedSymmetricEigen::Options options;
    options.modeCount = 3;
    options.maximumIterations = 3;
    options.eigenTolerance = 1.0e-12;
    if (!SparseGeneralizedSymmetricEigen::solve(k, m, options, result))
    {
        std::cerr << "sparse generalized eigen solve failed\n";
        return 1;
    }
    const double expected[] {1.0, 4.0, 9.0};
    for (std::size_t i = 0; i < 3; ++i)
        if (std::abs(result.eigenvalues[i] - expected[i]) > 1.0e-8)
        {
            std::cerr << "incorrect generalized eigenvalue\n";
            return 2;
        }

    // Verify M-orthonormality of returned eigenvectors.
    for (std::size_t i = 0; i < 3; ++i)
        for (std::size_t j = 0; j < 3; ++j)
        {
            double value = 0.0;
            for (std::size_t row = 0; row < 3; ++row)
                value += result.eigenvectors[row * 3 + i]
                    * m.values[row]
                    * result.eigenvectors[row * 3 + j];
            const auto target = i == j ? 1.0 : 0.0;
            if (std::abs(value - target) > 1.0e-8)
            {
                std::cerr << "eigenvectors are not M-orthonormal\n";
                return 3;
            }
        }

    // Build a non-diagonal SPD generalized problem with an exact spectrum.
    // For lower-triangular R and positive diagonal D:
    //   M=R^T*R, K=R^T*D*R, so K*x=lambda*M*x has lambda_i=D_ii.
    // This exercises the banded Cholesky and shift-invert projection without
    // relying on a diagonal matrix or a numerically generated reference.
    constexpr std::size_t n = 10;
    std::vector<double> transform(n * n, 0.0);
    std::vector<double> spectrum(n, 0.0);
    for (std::size_t row = 0; row < n; ++row)
    {
        transform[row * n + row] = 1.0 + 0.03 * static_cast<double>(row);
        if (row >= 1)
            transform[row * n + row - 1] = 0.08 + 0.01 * static_cast<double>(row);
        if (row >= 2)
            transform[row * n + row - 2] = -0.02;
        spectrum[row] = 1.25 + 0.6 * static_cast<double>(row);
    }

    std::vector<double> denseK(n * n, 0.0), denseM(n * n, 0.0);
    for (std::size_t row = 0; row < n; ++row)
        for (std::size_t column = row; column < n; ++column)
        {
            double stiffnessValue = 0.0;
            double massValue = 0.0;
            for (std::size_t inner = 0; inner < n; ++inner)
            {
                const auto left = transform[inner * n + row];
                const auto right = transform[inner * n + column];
                massValue += left * right;
                stiffnessValue += left * spectrum[inner] * right;
            }
            denseM[row * n + column] = massValue;
            denseM[column * n + row] = massValue;
            denseK[row * n + column] = stiffnessValue;
            denseK[column * n + row] = stiffnessValue;
        }

    const auto coupledK = denseToCsr(denseK, n);
    const auto coupledM = denseToCsr(denseM, n);
    SparseGeneralizedEigenResult coupled;
    SparseGeneralizedSymmetricEigen::Options coupledOptions;
    coupledOptions.modeCount = n;
    coupledOptions.maximumIterations = n;
    // A two-vector starting block must expand to the full requested spectrum.
    coupledOptions.startingBlockSize = 2;
    coupledOptions.eigenTolerance = 1.0e-14;
    if (!SparseGeneralizedSymmetricEigen::solve(
            coupledK, coupledM, coupledOptions, coupled)
        || coupled.dimension != n
        || coupled.eigenvalues.size() != n
        || coupled.eigenvectors.size() != n * n
        || coupled.residualBounds.size() != n)
    {
        std::cerr << "non-diagonal analytic generalized eigen solve failed\n";
        return 4;
    }

    for (std::size_t mode = 0; mode < n; ++mode)
        if (std::abs(coupled.eigenvalues[mode] - spectrum[mode]) > 1.0e-9)
        {
            std::cerr << "non-diagonal analytic eigenvalue mismatch at mode "
                      << mode << "\n";
            return 5;
        }

    std::vector<double> massProducts(n * n, 0.0);
    for (std::size_t mode = 0; mode < n; ++mode)
    {
        double residualSquared = 0.0;
        double directMassNorm = 0.0;
        for (std::size_t row = 0; row < n; ++row)
        {
            const auto phi = coupled.eigenvectors[row * n + mode];
            double kPhi = 0.0;
            double mPhi = 0.0;
            for (std::size_t column = 0; column < n; ++column)
            {
                const auto other = coupled.eigenvectors[column * n + mode];
                kPhi += denseK[row * n + column] * other;
                mPhi += denseM[row * n + column] * other;
            }
            const auto residual = kPhi - coupled.eigenvalues[mode] * mPhi;
            residualSquared += residual * residual;
            directMassNorm += phi * mPhi;
            massProducts[mode * n + row] = mPhi;
        }
        const auto directResidual = std::sqrt(residualSquared);
        if (!std::isfinite(directResidual) || directResidual >= 1.0e-9
            || std::abs(coupled.residualBounds[mode] - directResidual) > 1.0e-10
                * std::max(1.0, directResidual)
            || std::abs(directMassNorm - 1.0) >= 1.0e-9)
        {
            std::cerr << "non-diagonal eigenpair residual or mass norm failed at mode "
                      << mode << "\n";
            return 6;
        }
    }

    for (std::size_t leftMode = 0; leftMode < n; ++leftMode)
        for (std::size_t rightMode = 0; rightMode < n; ++rightMode)
        {
            double product = 0.0;
            for (std::size_t row = 0; row < n; ++row)
                product += coupled.eigenvectors[row * n + leftMode]
                    * massProducts[rightMode * n + row];
            const auto target = leftMode == rightMode ? 1.0 : 0.0;
            if (std::abs(product - target) >= 1.0e-9)
            {
                std::cerr << "non-diagonal eigenvectors are not M-orthonormal\n";
                return 7;
            }
        }


    // Validate the lowest part of a larger non-diagonal spectrum with a
    // deliberately truncated Krylov space. The exact spectrum remains known
    // because M=R^T*R and K=R^T*D*R, but only 56 of 64 basis vectors are built.
    // This prevents the small full-dimension regression above from being the
    // sole evidence for sparse partial-spectrum convergence.
    constexpr std::size_t partialN = 64;
    constexpr std::size_t partialModes = 6;
    constexpr std::size_t partialBasis = 56;
    std::vector<double> partialTransform(partialN * partialN, 0.0);
    std::vector<double> partialSpectrum(partialN, 0.0);
    for (std::size_t row = 0; row < partialN; ++row)
    {
        partialTransform[row * partialN + row]
            = 1.0 + 0.003 * static_cast<double>(row);
        if (row >= 1)
            partialTransform[row * partialN + row - 1]
                = 0.09 + 0.0005 * static_cast<double>(row);
        if (row >= 2)
            partialTransform[row * partialN + row - 2] = -0.025;
        partialSpectrum[row] = 0.75 + 0.5 * static_cast<double>(row);
    }

    std::vector<double> partialDenseK(partialN * partialN, 0.0);
    std::vector<double> partialDenseM(partialN * partialN, 0.0);
    for (std::size_t row = 0; row < partialN; ++row)
        for (std::size_t column = row; column < partialN; ++column)
        {
            double stiffnessValue = 0.0;
            double massValue = 0.0;
            for (std::size_t inner = 0; inner < partialN; ++inner)
            {
                const auto left = partialTransform[inner * partialN + row];
                const auto right = partialTransform[inner * partialN + column];
                massValue += left * right;
                stiffnessValue += left * partialSpectrum[inner] * right;
            }
            partialDenseM[row * partialN + column] = massValue;
            partialDenseM[column * partialN + row] = massValue;
            partialDenseK[row * partialN + column] = stiffnessValue;
            partialDenseK[column * partialN + row] = stiffnessValue;
        }

    const auto partialK = denseToCsr(partialDenseK, partialN);
    const auto partialM = denseToCsr(partialDenseM, partialN);
    SparseGeneralizedEigenResult partial;
    SparseGeneralizedSymmetricEigen::Options partialOptions;
    partialOptions.modeCount = partialModes;
    partialOptions.maximumIterations = partialBasis;
    partialOptions.eigenTolerance = 1.0e-14;
    if (!SparseGeneralizedSymmetricEigen::solve(
            partialK, partialM, partialOptions, partial)
        || partial.dimension != partialN
        || partial.iterations != partialBasis
        || partial.iterations >= partialN
        || partial.eigenvalues.size() != partialModes
        || partial.eigenvectors.size() != partialN * partialModes
        || partial.residualBounds.size() != partialModes)
    {
        std::cerr << "truncated non-diagonal generalized eigen solve failed\n";
        return 8;
    }

    std::vector<double> partialMassProducts(partialModes * partialN, 0.0);
    for (std::size_t mode = 0; mode < partialModes; ++mode)
    {
        const auto expectedEigenvalue = partialSpectrum[mode];
        if (std::abs(partial.eigenvalues[mode] - expectedEigenvalue)
            > 1.0e-8 * std::max(1.0, std::abs(expectedEigenvalue)))
        {
            std::cerr << "truncated non-diagonal eigenvalue mismatch at mode "
                      << mode << "\n";
            return 9;
        }

        double residualSquared = 0.0;
        double directMassNorm = 0.0;
        for (std::size_t row = 0; row < partialN; ++row)
        {
            const auto phi = partial.eigenvectors[row * partialModes + mode];
            double kPhi = 0.0;
            double mPhi = 0.0;
            for (std::size_t column = 0; column < partialN; ++column)
            {
                const auto other =
                    partial.eigenvectors[column * partialModes + mode];
                kPhi += partialDenseK[row * partialN + column] * other;
                mPhi += partialDenseM[row * partialN + column] * other;
            }
            const auto residual =
                kPhi - partial.eigenvalues[mode] * mPhi;
            residualSquared += residual * residual;
            directMassNorm += phi * mPhi;
            partialMassProducts[mode * partialN + row] = mPhi;
        }
        const auto directResidual = std::sqrt(residualSquared);
        if (!std::isfinite(directResidual) || directResidual >= 1.0e-6
            || std::abs(partial.residualBounds[mode] - directResidual)
                > 1.0e-10 * std::max(1.0, directResidual)
            || std::abs(directMassNorm - 1.0) >= 1.0e-9)
        {
            std::cerr << "truncated eigenpair residual or mass norm failed at mode "
                      << mode << "\n";
            return 10;
        }
    }

    for (std::size_t leftMode = 0; leftMode < partialModes; ++leftMode)
        for (std::size_t rightMode = 0; rightMode < partialModes; ++rightMode)
        {
            double product = 0.0;
            for (std::size_t row = 0; row < partialN; ++row)
                product += partial.eigenvectors[row * partialModes + leftMode]
                    * partialMassProducts[rightMode * partialN + row];
            const auto target = leftMode == rightMode ? 1.0 : 0.0;
            if (std::abs(product - target) >= 1.0e-9)
            {
                std::cerr << "truncated eigenvectors are not M-orthonormal\n";
                return 11;
            }
        }


    // Repeat the partial-spectrum fixture under changed physical units.
    // K is scaled by 1e-6 and M by 1e6, so lambda scales by 1e-12.
    auto scaledK = partialK;
    auto scaledM = partialM;
    for (auto& value : scaledK.values) value *= 1.0e-6;
    for (auto& value : scaledM.values) value *= 1.0e6;

    SparseGeneralizedEigenResult scaled;
    SparseGeneralizedSymmetricEigen::Options scaledOptions = partialOptions;
    if (!SparseGeneralizedSymmetricEigen::solve(scaledK, scaledM, scaledOptions, scaled)
        || scaled.dimension != partialN || scaled.iterations != partialBasis
        || scaled.eigenvalues.size() != partialModes
        || scaled.eigenvectors.size() != partialN * partialModes
        || scaled.residualBounds.size() != partialModes)
    {
        std::cerr << "scaled non-diagonal generalized eigen solve failed\n";
        return 12;
    }

    std::vector<double> scaledMassProducts(partialModes * partialN, 0.0);
    for (std::size_t mode = 0; mode < partialModes; ++mode)
    {
        const auto expectedEigenvalue = partialSpectrum[mode] * 1.0e-12;
        if (std::abs(scaled.eigenvalues[mode] - expectedEigenvalue)
            > 1.0e-8 * std::abs(expectedEigenvalue))
        {
            std::cerr << "scaled generalized eigenvalue mismatch at mode "
                      << mode << "\n";
            return 13;
        }

        double residualSquared = 0.0;
        double stiffnessSquared = 0.0;
        double massTermSquared = 0.0;
        double directMassNorm = 0.0;
        for (std::size_t row = 0; row < partialN; ++row)
        {
            const auto phi = scaled.eigenvectors[row * partialModes + mode];
            double kPhi = 0.0;
            double mPhi = 0.0;
            for (std::size_t column = 0; column < partialN; ++column)
            {
                const auto other = scaled.eigenvectors[column * partialModes + mode];
                kPhi += partialDenseK[row * partialN + column] * other;
                mPhi += partialDenseM[row * partialN + column] * other;
            }
            const auto stiffnessTerm = 1.0e-6 * kPhi;
            const auto massTerm = scaled.eigenvalues[mode] * 1.0e6 * mPhi;
            const auto residual = stiffnessTerm - massTerm;
            residualSquared += residual * residual;
            stiffnessSquared += stiffnessTerm * stiffnessTerm;
            massTermSquared += massTerm * massTerm;
            directMassNorm += phi * (1.0e6 * mPhi);
            scaledMassProducts[mode * partialN + row] = 1.0e6 * mPhi;
        }
        const auto directResidual = std::sqrt(residualSquared);
        const auto residualScale = std::sqrt(stiffnessSquared)
            + std::sqrt(massTermSquared);
        const auto relativeResidual = directResidual
            / std::max(residualScale, std::numeric_limits<double>::min());
        if (!std::isfinite(relativeResidual) || relativeResidual >= 2.0e-6
            || std::abs(scaled.residualBounds[mode] - directResidual)
                > 1.0e-9 * std::max(residualScale, directResidual)
            || std::abs(directMassNorm - 1.0) >= 1.0e-9)
        {
            std::cerr << "scaled generalized residual or mass norm failed at mode "
                      << mode << "\n";
            return 14;
        }
    }

    for (std::size_t leftMode = 0; leftMode < partialModes; ++leftMode)
        for (std::size_t rightMode = 0; rightMode < partialModes; ++rightMode)
        {
            double product = 0.0;
            for (std::size_t row = 0; row < partialN; ++row)
                product += scaled.eigenvectors[row * partialModes + leftMode]
                    * scaledMassProducts[rightMode * partialN + row];
            const auto target = leftMode == rightMode ? 1.0 : 0.0;
            if (std::abs(product - target) >= 1.0e-9)
            {
                std::cerr << "scaled eigenvectors are not M-orthonormal\n";
                return 15;
            }
        }

    // An exactly repeated low-frequency spectrum requires multiple
    // independent starting directions: one scalar Krylov chain can represent
    // only one vector from each repeated eigenspace. Keep the basis truncated
    // (42/64) while requesting all three vectors at each of two repeated
    // eigenvalues in a non-diagonal SPD generalized problem.
    constexpr std::size_t repeatedN = 64;
    constexpr std::size_t repeatedModeCount = 6;
    constexpr std::size_t repeatedBasisSize = 42;
    std::vector<double> repeatedTransform(repeatedN * repeatedN, 0.0);
    std::vector<double> repeatedSpectrum(repeatedN, 0.0);
    for (std::size_t row = 0; row < repeatedN; ++row)
    {
        repeatedTransform[row * repeatedN + row]
            = 1.0 + 0.003 * static_cast<double>(row);
        if (row >= 1)
            repeatedTransform[row * repeatedN + row - 1]
                = 0.08 + 0.001 * static_cast<double>(row);
        if (row >= 2)
            repeatedTransform[row * repeatedN + row - 2] = -0.02;
        repeatedSpectrum[row] = row < 3 ? 1.0
            : row < 6 ? 2.0
            : 20.0 + 2.0 * static_cast<double>(row - 6);
    }

    std::vector<double> repeatedDenseK(repeatedN * repeatedN, 0.0);
    std::vector<double> repeatedDenseM(repeatedN * repeatedN, 0.0);
    for (std::size_t row = 0; row < repeatedN; ++row)
        for (std::size_t column = row; column < repeatedN; ++column)
        {
            double stiffnessValue = 0.0;
            double massValue = 0.0;
            for (std::size_t inner = 0; inner < repeatedN; ++inner)
            {
                const auto left = repeatedTransform[inner * repeatedN + row];
                const auto right = repeatedTransform[inner * repeatedN + column];
                massValue += left * right;
                stiffnessValue += left * repeatedSpectrum[inner] * right;
            }
            repeatedDenseM[row * repeatedN + column] = massValue;
            repeatedDenseM[column * repeatedN + row] = massValue;
            repeatedDenseK[row * repeatedN + column] = stiffnessValue;
            repeatedDenseK[column * repeatedN + row] = stiffnessValue;
        }

    const auto repeatedK = denseToCsr(repeatedDenseK, repeatedN);
    const auto repeatedM = denseToCsr(repeatedDenseM, repeatedN);
    SparseGeneralizedEigenResult repeated;
    SparseGeneralizedSymmetricEigen::Options repeatedOptions;
    repeatedOptions.modeCount = repeatedModeCount;
    repeatedOptions.maximumIterations = repeatedBasisSize;
    // The two requested low-frequency clusters each have multiplicity three.
    // Use six deterministic starting directions so the block has enough rank
    // to capture both complete eigenspaces without relying on an accidental
    // three-vector projection being well-conditioned in each cluster.
    repeatedOptions.startingBlockSize = repeatedModeCount;
    repeatedOptions.eigenTolerance = 1.0e-14;
    if (!SparseGeneralizedSymmetricEigen::solve(
            repeatedK, repeatedM, repeatedOptions, repeated)
        || repeated.dimension != repeatedN
        || repeated.iterations != repeatedBasisSize
        || repeated.eigenvalues.size() != repeatedModeCount
        || repeated.eigenvectors.size() != repeatedN * repeatedModeCount
        || repeated.residualBounds.size() != repeatedModeCount)
    {
        std::cerr << "repeated-spectrum generalized eigen solve failed\n";
        return 16;
    }

    std::vector<double> repeatedMassProducts(
        repeatedModeCount * repeatedN, 0.0);
    for (std::size_t mode = 0; mode < repeatedModeCount; ++mode)
    {
        const auto expectedEigenvalue = repeatedSpectrum[mode];
        if (std::abs(repeated.eigenvalues[mode] - expectedEigenvalue)
            > 1.0e-7 * expectedEigenvalue)
        {
            std::cerr << "repeated eigenvalue multiplicity mismatch at mode "
                      << mode << "\n";
            return 17;
        }

        double residualSquared = 0.0;
        double stiffnessSquared = 0.0;
        double massTermSquared = 0.0;
        double directMassNorm = 0.0;
        for (std::size_t row = 0; row < repeatedN; ++row)
        {
            const auto phi = repeated.eigenvectors[
                row * repeatedModeCount + mode];
            double kPhi = 0.0;
            double mPhi = 0.0;
            for (std::size_t column = 0; column < repeatedN; ++column)
            {
                const auto other = repeated.eigenvectors[
                    column * repeatedModeCount + mode];
                kPhi += repeatedDenseK[row * repeatedN + column] * other;
                mPhi += repeatedDenseM[row * repeatedN + column] * other;
            }
            const auto stiffnessTerm = kPhi;
            const auto massTerm = repeated.eigenvalues[mode] * mPhi;
            const auto residual = stiffnessTerm - massTerm;
            residualSquared += residual * residual;
            stiffnessSquared += stiffnessTerm * stiffnessTerm;
            massTermSquared += massTerm * massTerm;
            directMassNorm += phi * mPhi;
            repeatedMassProducts[mode * repeatedN + row] = mPhi;
        }
        const auto directResidual = std::sqrt(residualSquared);
        const auto residualScale = std::sqrt(stiffnessSquared)
            + std::sqrt(massTermSquared);
        const auto relativeResidual = directResidual
            / std::max(residualScale, std::numeric_limits<double>::min());
        if (!std::isfinite(relativeResidual) || relativeResidual >= 2.0e-6
            || std::abs(repeated.residualBounds[mode] - directResidual)
                > 1.0e-9 * std::max(1.0, directResidual)
            || std::abs(directMassNorm - 1.0) >= 1.0e-9)
        {
            std::cerr << "repeated-spectrum residual or mass norm failed at mode "
                      << mode << "\n";
            return 18;
        }
    }

    for (std::size_t leftMode = 0; leftMode < repeatedModeCount; ++leftMode)
        for (std::size_t rightMode = 0; rightMode < repeatedModeCount; ++rightMode)
        {
            double product = 0.0;
            for (std::size_t row = 0; row < repeatedN; ++row)
                product += repeated.eigenvectors[
                    row * repeatedModeCount + leftMode]
                    * repeatedMassProducts[rightMode * repeatedN + row];
            const auto target = leftMode == rightMode ? 1.0 : 0.0;
            if (std::abs(product - target) >= 1.0e-8)
            {
                std::cerr << "repeated eigenvectors are not M-orthonormal\n";
                return 19;
            }
        }

    std::cout << "repeated low-eigenvalue multiplicities, residuals and "
              << "mass orthogonality passed; partial basis="
              << repeated.iterations << "/" << repeatedN << "\n";

    std::cout << "scaled generalized spectrum, residuals and mass orthogonality passed\n";
    std::cout << "sparse generalized eigen tests passed; "
              << "full and truncated non-diagonal SPD spectra, residuals "
              << "and mass orthogonality passed; partial basis="
              << partial.iterations << "/" << partialN << "\n";
    return 0;
}
