#pragma once

#include <array>
#include <cmath>
#include <cstddef>

namespace gameand::physics
{
// Two-node Euler-Bernoulli bending element for an individual soundboard rib.
// Local coordinates are [w1, dw/ds1, w2, dw/ds2]. A rib running along mesh x
// couples to plate [w, wx] DOFs; a rib along mesh y couples to [w, wy].
// SI inputs: Young's modulus (Pa), second moment (m^4), area (m^2),
// density (kg/m^3), and span (m). This element is FP64 and offline-assembled.
struct OrthotropicPlateRibElement
{
    static constexpr std::size_t dofCount = 4;
    using Matrix = std::array<double, dofCount * dofCount>;

    static bool calculate(double spanMetres, double youngsModulusPa,
        double secondMomentMetres4, double crossSectionAreaMetres2,
        double densityKgPerCubicMetre, Matrix& stiffness,
        Matrix& mass) noexcept
    {
        stiffness = {};
        mass = {};
        if (!std::isfinite(spanMetres) || !std::isfinite(youngsModulusPa)
            || !std::isfinite(secondMomentMetres4)
            || !std::isfinite(crossSectionAreaMetres2)
            || !std::isfinite(densityKgPerCubicMetre)
            || spanMetres <= 0.0 || youngsModulusPa <= 0.0
            || secondMomentMetres4 <= 0.0 || crossSectionAreaMetres2 <= 0.0
            || densityKgPerCubicMetre <= 0.0)
            return false;

        const auto rigidity = youngsModulusPa * secondMomentMetres4;
        const auto span2 = spanMetres * spanMetres;
        const auto span3 = span2 * spanMetres;
        const auto stiffnessScale = rigidity / span3;
        const double k[16] {
            12.0, 6.0*spanMetres, -12.0, 6.0*spanMetres,
            6.0*spanMetres, 4.0*span2, -6.0*spanMetres, 2.0*span2,
            -12.0, -6.0*spanMetres, 12.0, -6.0*spanMetres,
            6.0*spanMetres, 2.0*span2, -6.0*spanMetres, 4.0*span2
        };
        const auto massScale = densityKgPerCubicMetre
            * crossSectionAreaMetres2 * spanMetres / 420.0;
        const double m[16] {
            156.0, 22.0*spanMetres, 54.0, -13.0*spanMetres,
            22.0*spanMetres, 4.0*span2, 13.0*spanMetres, -3.0*span2,
            54.0, 13.0*spanMetres, 156.0, -22.0*spanMetres,
            -13.0*spanMetres, -3.0*span2, -22.0*spanMetres, 4.0*span2
        };
        for (std::size_t i = 0; i < 16; ++i)
        {
            stiffness[i] = stiffnessScale * k[i];
            mass[i] = massScale * m[i];
            if (!std::isfinite(stiffness[i]) || !std::isfinite(mass[i]))
            {
                stiffness = {};
                mass = {};
                return false;
            }
        }
        return true;
    }
};
} // namespace gameand::physics
