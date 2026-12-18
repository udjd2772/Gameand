#pragma once

#include <cmath>
#include <cstddef>

namespace gameand::physics
{
// Orthotropic Kirchhoff-Love plate material in its principal material axes.
// All elastic inputs are SI units: Pa, Pa, Pa, dimensionless, metres.
struct OrthotropicPlateBendingRigidity
{
    double d11NewtonMetres = 0.0;
    double d22NewtonMetres = 0.0;
    double d12NewtonMetres = 0.0;
    double d66NewtonMetres = 0.0;
    // Rotated-axis couplings in the engineering-curvature basis
    // [kxx, kyy, 2*kxy]. They are zero in the material principal axes.
    double d16NewtonMetres = 0.0;
    double d26NewtonMetres = 0.0;
    double kirchhoffMixedNewtonMetres = 0.0;
    double kirchhoffMixedCouplingRatio = 0.0;
    double poissonTransverseLongitudinal = 0.0;

    // Transform the full orthotropic bending tensor into element/global axes.
    // The engineering-curvature vector is [kxx, kyy, 2*kxy], so the
    // constitutive matrix is symmetric 3x3 and generally contains D16/D26.
    // Keeping these terms is essential when the grain/material axes are not
    // aligned with the plate mesh.
    bool rotated(double angleRadians,
                 OrthotropicPlateBendingRigidity& result) const noexcept
    {
        result = {};
        if (!std::isfinite(angleRadians)
            || !std::isfinite(d11NewtonMetres)
            || !std::isfinite(d22NewtonMetres)
            || !std::isfinite(d12NewtonMetres)
            || !std::isfinite(d66NewtonMetres)
            || d11NewtonMetres <= 0.0 || d22NewtonMetres <= 0.0
            || d66NewtonMetres <= 0.0)
            return false;
        const auto determinant = d11NewtonMetres * d22NewtonMetres
            - d12NewtonMetres * d12NewtonMetres;
        if (!std::isfinite(determinant) || determinant <= 0.0)
            return false;

        const auto c = std::cos(angleRadians);
        const auto s = std::sin(angleRadians);
        const auto c2 = c * c, s2 = s * s, cs = c * s;
        const double t[3][3] {
            { c2, s2, cs },
            { s2, c2, -cs },
            { -2.0 * cs, 2.0 * cs, c2 - s2 }
        };
        const double d[3][3] {
            { d11NewtonMetres, d12NewtonMetres, 0.0 },
            { d12NewtonMetres, d22NewtonMetres, 0.0 },
            { 0.0, 0.0, d66NewtonMetres }
        };
        double dt[3][3] {};
        for (std::size_t i = 0; i < 3; ++i)
            for (std::size_t j = 0; j < 3; ++j)
                for (std::size_t k = 0; k < 3; ++k)
                    for (std::size_t l = 0; l < 3; ++l)
                        dt[i][j] += t[k][i] * d[k][l] * t[l][j];
        result.d11NewtonMetres = dt[0][0];
        result.d22NewtonMetres = dt[1][1];
        result.d12NewtonMetres = 0.5 * (dt[0][1] + dt[1][0]);
        result.d16NewtonMetres = 0.5 * (dt[0][2] + dt[2][0]);
        result.d26NewtonMetres = 0.5 * (dt[1][2] + dt[2][1]);
        result.d66NewtonMetres = dt[2][2];
        result.kirchhoffMixedNewtonMetres = result.d12NewtonMetres
            + 2.0 * result.d66NewtonMetres;
        const auto scale = result.d11NewtonMetres * result.d22NewtonMetres;
        const auto leadingMinor = result.d11NewtonMetres * result.d22NewtonMetres
            - result.d12NewtonMetres * result.d12NewtonMetres;
        const auto det = result.d11NewtonMetres * result.d22NewtonMetres
            * result.d66NewtonMetres
            + 2.0 * result.d12NewtonMetres * result.d16NewtonMetres
                * result.d26NewtonMetres
            - result.d11NewtonMetres * result.d26NewtonMetres * result.d26NewtonMetres
            - result.d22NewtonMetres * result.d16NewtonMetres * result.d16NewtonMetres
            - result.d66NewtonMetres * result.d12NewtonMetres * result.d12NewtonMetres;
        if (!std::isfinite(result.d11NewtonMetres)
            || !std::isfinite(result.d22NewtonMetres)
            || !std::isfinite(result.d12NewtonMetres)
            || !std::isfinite(result.d16NewtonMetres)
            || !std::isfinite(result.d26NewtonMetres)
            || !std::isfinite(result.d66NewtonMetres)
            || result.d11NewtonMetres <= 0.0 || result.d22NewtonMetres <= 0.0
            || result.d66NewtonMetres <= 0.0 || !std::isfinite(leadingMinor)
            || leadingMinor <= 0.0 || !std::isfinite(det)
            || det <= 64.0 * 2.2204460492503131e-16
                * scale * result.d66NewtonMetres)
        {
            result = {};
            return false;
        }
        result.kirchhoffMixedCouplingRatio =
            result.kirchhoffMixedNewtonMetres / std::sqrt(scale);
        return std::isfinite(result.kirchhoffMixedCouplingRatio);
    }

};

struct OrthotropicPlateMaterial
{
    double youngLongitudinalPa = 0.0;
    double youngTransversePa = 0.0;
    double shearInPlanePa = 0.0;
    double poissonLongitudinalTransverse = 0.0;
    double thicknessMetres = 0.0;

    // Plane-stress reciprocity: nu21/E2 = nu12/E1.
    // Returns the complete bending constitutive coefficients:
    // D11, D22, D12 and D66. For a Kirchhoff plate the mixed derivative
    // coefficient is D12 + 2*D66, not D12 alone.
    bool calculateBendingRigidity(OrthotropicPlateBendingRigidity& result) const noexcept
    {
        result = {};
        if (!std::isfinite(youngLongitudinalPa)
            || !std::isfinite(youngTransversePa)
            || !std::isfinite(shearInPlanePa)
            || !std::isfinite(poissonLongitudinalTransverse)
            || !std::isfinite(thicknessMetres)
            || youngLongitudinalPa <= 0.0 || youngTransversePa <= 0.0
            || shearInPlanePa <= 0.0 || thicknessMetres <= 0.0
            || std::abs(poissonLongitudinalTransverse) >= 1.0)
            return false;

        const auto nu21 = poissonLongitudinalTransverse
            * youngTransversePa / youngLongitudinalPa;
        const auto denominator = 1.0
            - poissonLongitudinalTransverse * nu21;
        if (!std::isfinite(nu21) || !std::isfinite(denominator)
            || denominator <= 0.0)
            return false;

        const auto h2 = thicknessMetres * thicknessMetres;
        const auto h3 = h2 * thicknessMetres;
        const auto factor = h3 / (12.0 * denominator);
        result.d11NewtonMetres = youngLongitudinalPa * factor;
        result.d22NewtonMetres = youngTransversePa * factor;
        result.d12NewtonMetres = poissonLongitudinalTransverse
            * youngTransversePa * factor;
        result.d66NewtonMetres = shearInPlanePa * h3 / 12.0;
        result.kirchhoffMixedNewtonMetres = result.d12NewtonMetres
            + 2.0 * result.d66NewtonMetres;
        result.poissonTransverseLongitudinal = nu21;

        const auto determinant = result.d11NewtonMetres
            * result.d22NewtonMetres
            - result.d12NewtonMetres * result.d12NewtonMetres;
        const auto scale = result.d11NewtonMetres * result.d22NewtonMetres;
        if (!std::isfinite(result.d11NewtonMetres)
            || !std::isfinite(result.d22NewtonMetres)
            || !std::isfinite(result.d12NewtonMetres)
            || !std::isfinite(result.d66NewtonMetres)
            || !std::isfinite(result.kirchhoffMixedNewtonMetres)
            || !std::isfinite(determinant)
            || result.d11NewtonMetres <= 0.0
            || result.d22NewtonMetres <= 0.0
            || result.d66NewtonMetres <= 0.0
            || determinant <= 64.0 * 2.2204460492503131e-16 * scale)
        {
            result = {};
            return false;
        }

        result.kirchhoffMixedCouplingRatio =
            result.kirchhoffMixedNewtonMetres
            / std::sqrt(scale);
        if (!std::isfinite(result.kirchhoffMixedCouplingRatio))
        {
            result = {};
            return false;
        }
        return true;
    }
};
} // namespace gameand::physics
