#pragma once
#include <cstddef>
#include <vector>
namespace gameand::physics
{
struct GeneralizedSymmetricEigenResult
{
    std::vector<double> eigenvalues;
    std::vector<double> eigenvectors; // row-major; columns are M-orthonormal modes
};
// Offline dense solver for K*x=lambda*M*x, with symmetric K and SPD M.
// Allocation-using; never call from an audio callback.
bool solveGeneralizedSymmetricEigen(const std::vector<double>& stiffness,
    const std::vector<double>& mass, std::size_t dimension,
    GeneralizedSymmetricEigenResult& result,
    double relativeTolerance = 1.0e-12, std::size_t maximumSweeps = 80);
}
