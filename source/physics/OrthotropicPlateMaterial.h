#pragma once

#include <cmath>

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
    double kirchhoffMixedNewtonMetres = 0.0;
    double kirchhoffMixedCouplingRatio = 0.0;
    double poissonTransverseLongitudinal = 0.0;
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
