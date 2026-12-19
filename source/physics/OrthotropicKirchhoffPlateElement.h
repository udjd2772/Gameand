#pragma once
#include "OrthotropicPlateMaterial.h"
#include <array>
#include <cmath>
#include <cstddef>

namespace gameand::physics
{
// Four-node, 16-DOF tensor-product cubic Hermite Kirchhoff plate element.
// Each corner carries [w, dw/dx, dw/dy, d2w/dxdy]. Shared nodal derivative
// DOFs make the interpolation C1-conforming across rectangular element edges.
// Material principal axes must align with element x/y axes. The consistent
// mass matrix uses the supplied areal density in kg/m^2.
struct OrthotropicKirchhoffPlateElement
{
    static constexpr std::size_t dofCount = 16;
    using Matrix = std::array<double, dofCount * dofCount>;

    static bool calculate(double lx, double ly, double arealDensity,
        const OrthotropicPlateBendingRigidity& d,
        Matrix& stiffness, Matrix& mass) noexcept
    {
        stiffness = {};
        mass = {};
        if (!std::isfinite(lx) || !std::isfinite(ly)
            || !std::isfinite(arealDensity) || lx <= 0.0 || ly <= 0.0
            || arealDensity <= 0.0 || !validRigidity(d))
            return false;

        constexpr std::array<double, 4> p {
            0.06943184420297371, 0.33000947820757187,
            0.6699905217924281, 0.9305681557970262
        };
        constexpr std::array<double, 4> w {
            0.1739274225687269, 0.3260725774312731,
            0.3260725774312731, 0.1739274225687269
        };
        const auto jacobian = lx * ly;
        for (std::size_t gy = 0; gy < 4; ++gy)
        {
            const auto by = basis(p[gy], ly);
            for (std::size_t gx = 0; gx < 4; ++gx)
            {
                const auto bx = basis(p[gx], lx);
                std::array<double, dofCount> n {}, xx {}, yy {}, xy {};
                for (std::size_t iy = 0; iy < 4; ++iy)
                    for (std::size_t ix = 0; ix < 4; ++ix)
                    {
                        const auto node = (ix / 2) + 2 * (iy / 2);
                        const bool sx = (ix % 2) != 0;
                        const bool sy = (iy % 2) != 0;
                        const auto component = sx ? (sy ? 3u : 1u)
                                                   : (sy ? 2u : 0u);
                        const auto q = node * 4 + component;
                        n[q] = bx.v[ix] * by.v[iy];
                        xx[q] = bx.d2[ix] * by.v[iy];
                        yy[q] = bx.v[ix] * by.d2[iy];
                        xy[q] = bx.d1[ix] * by.d1[iy];
                    }
                const auto weight = w[gx] * w[gy] * jacobian;
                for (std::size_t i = 0; i < dofCount; ++i)
                    for (std::size_t j = 0; j < dofCount; ++j)
                    {
                        const auto bending =
                            d.d11NewtonMetres * xx[i] * xx[j]
                            + d.d12NewtonMetres
                                * (xx[i] * yy[j] + yy[i] * xx[j])
                            + d.d22NewtonMetres * yy[i] * yy[j]
                            + 2.0 * d.d16NewtonMetres
                * (xx[i] * xy[j] + xy[i] * xx[j])
            + 2.0 * d.d26NewtonMetres
                * (yy[i] * xy[j] + xy[i] * yy[j])
            + 4.0 * d.d66NewtonMetres * xy[i] * xy[j];
                        stiffness[i * dofCount + j] += weight * bending;
                        mass[i * dofCount + j] += weight * arealDensity
                            * n[i] * n[j];
                    }
            }
        }
        for (const auto value : stiffness)
            if (!std::isfinite(value)) { stiffness = {}; mass = {}; return false; }
        for (const auto value : mass)
            if (!std::isfinite(value)) { stiffness = {}; mass = {}; return false; }
        return true;
    }


    // Initial-stress (geometric) stiffness for a plate carrying in-plane
    // membrane resultants Nxx, Nyy and Nxy [N/m]. Positive normal resultants
    // are tensile; compressive prestress may reduce tangent stiffness and
    // trigger buckling. This is assembled separately from bending rigidity.
    static bool calculateGeometricStiffness(double lx, double ly,
        double nxxNewtonPerMetre, double nyyNewtonPerMetre,
        double nxyNewtonPerMetre, Matrix& geometric) noexcept
    {
        geometric = {};
        if (!std::isfinite(lx) || !std::isfinite(ly)
            || !std::isfinite(nxxNewtonPerMetre)
            || !std::isfinite(nyyNewtonPerMetre)
            || !std::isfinite(nxyNewtonPerMetre)
            || lx <= 0.0 || ly <= 0.0)
            return false;
        constexpr std::array<double, 4> p {
            0.06943184420297371, 0.33000947820757187,
            0.6699905217924281, 0.9305681557970262
        };
        constexpr std::array<double, 4> w {
            0.1739274225687269, 0.3260725774312731,
            0.3260725774312731, 0.1739274225687269
        };
        const auto jacobian = lx * ly;
        for (std::size_t gy = 0; gy < 4; ++gy)
        {
            const auto by = basis(p[gy], ly);
            for (std::size_t gx = 0; gx < 4; ++gx)
            {
                const auto bx = basis(p[gx], lx);
                std::array<double, dofCount> nx {}, ny {};
                for (std::size_t iy = 0; iy < 4; ++iy)
                    for (std::size_t ix = 0; ix < 4; ++ix)
                    {
                        const auto node = (ix / 2) + 2 * (iy / 2);
                        const bool sx = (ix % 2) != 0;
                        const bool sy = (iy % 2) != 0;
                        const auto component = sx ? (sy ? 3u : 1u)
                                                   : (sy ? 2u : 0u);
                        const auto q = node * 4 + component;
                        nx[q] = bx.d1[ix] * by.v[iy];
                        ny[q] = bx.v[ix] * by.d1[iy];
                    }
                const auto weight = w[gx] * w[gy] * jacobian;
                for (std::size_t i = 0; i < dofCount; ++i)
                    for (std::size_t j = 0; j < dofCount; ++j)
                        geometric[i * dofCount + j] += weight
                            * (nxxNewtonPerMetre * nx[i] * nx[j]
                                + nyyNewtonPerMetre * ny[i] * ny[j]
                                + nxyNewtonPerMetre
                                    * (nx[i] * ny[j] + ny[i] * nx[j]));
            }
        }
        for (const auto value : geometric)
            if (!std::isfinite(value)) { geometric = {}; return false; }
        return true;
    }

private:
    struct Basis
    {
        std::array<double, 4> v {}, d1 {}, d2 {};
    };

    static Basis basis(double t, double length) noexcept
    {
        const auto t2 = t * t;
        const auto t3 = t2 * t;
        Basis b {};
        b.v = { 1.0 - 3.0*t2 + 2.0*t3,
            length*(t - 2.0*t2 + t3), 3.0*t2 - 2.0*t3,
            length*(-t2 + t3) };
        b.d1 = { (-6.0*t + 6.0*t2)/length,
            1.0 - 4.0*t + 3.0*t2, (6.0*t - 6.0*t2)/length,
            -2.0*t + 3.0*t2 };
        b.d2 = { (-6.0 + 12.0*t)/(length*length),
            (-4.0 + 6.0*t)/length, (6.0 - 12.0*t)/(length*length),
            (-2.0 + 6.0*t)/length };
        return b;
    }

    static bool validRigidity(const OrthotropicPlateBendingRigidity& d) noexcept
    {
        if (!std::isfinite(d.d11NewtonMetres)
            || !std::isfinite(d.d22NewtonMetres)
            || !std::isfinite(d.d12NewtonMetres)
            || !std::isfinite(d.d66NewtonMetres)
            || !std::isfinite(d.d16NewtonMetres)
            || !std::isfinite(d.d26NewtonMetres)
            || d.d11NewtonMetres <= 0.0 || d.d22NewtonMetres <= 0.0
            || d.d66NewtonMetres <= 0.0)
            return false;
        const auto leadingMinor = d.d11NewtonMetres * d.d22NewtonMetres
            - d.d12NewtonMetres * d.d12NewtonMetres;
        const auto determinant = d.d11NewtonMetres * d.d22NewtonMetres
            * d.d66NewtonMetres
            + 2.0 * d.d12NewtonMetres * d.d16NewtonMetres
                * d.d26NewtonMetres
            - d.d11NewtonMetres * d.d26NewtonMetres * d.d26NewtonMetres
            - d.d22NewtonMetres * d.d16NewtonMetres * d.d16NewtonMetres
            - d.d66NewtonMetres * d.d12NewtonMetres * d.d12NewtonMetres;
        const auto scale = d.d11NewtonMetres * d.d22NewtonMetres
            * d.d66NewtonMetres;
        return std::isfinite(leadingMinor) && leadingMinor > 0.0
            && std::isfinite(determinant) && std::isfinite(scale)
            && determinant > 64.0 * 2.2204460492503131e-16 * scale;
    }
};
} // namespace gameand::physics
