#include "SparseGeneralizedSymmetricEigen.h"
#include "GeneralizedSymmetricEigen.h"
#include <algorithm>
#include <cmath>
#include <iostream>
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

    std::cout << "sparse generalized eigen tests passed; "
              << "non-diagonal SPD spectrum, residuals and mass orthogonality passed\n";
    return 0;
}
