#include "SparseGeneralizedSymmetricEigen.h"
#include "GeneralizedSymmetricEigen.h"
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
    std::cout << "sparse generalized eigen tests passed\n";
    return 0;
}
