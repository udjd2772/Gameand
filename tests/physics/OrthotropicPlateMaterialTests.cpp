#include "OrthotropicPlateMaterial.h"

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <iostream>

using namespace gameand::physics;

namespace
{
void require(bool condition, const char* message)
{
    if (!condition)
    {
        std::cerr << "FAILED: " << message << '\n';
        std::exit(1);
    }
}
}

int main()
{
    const OrthotropicPlateMaterial spruce {
        15.8e9, 0.85e9, 0.84e9, 0.3, 0.01
    };
    OrthotropicPlateBendingRigidity d {};
    require(spruce.calculateBendingRigidity(d),
        "literature spruce orthotropic material must be stable");
    const auto nu21 = 0.3 * 0.85 / 15.8;
    require(std::abs(d.poissonTransverseLongitudinal - nu21) < 1.0e-15,
        "transverse Poisson ratio must obey plane-stress reciprocity");
    require(std::abs(d.kirchhoffMixedCouplingRatio
        - 0.5257913865833348) < 2.0e-14,
        "Kirchhoff mixed coefficient must include D12 plus 2*D66");
    require(std::abs(d.kirchhoffMixedNewtonMetres
        - (d.d12NewtonMetres + 2.0 * d.d66NewtonMetres)) < 1.0e-13,
        "mixed bending coefficient must preserve separate D12 and D66 terms");

    const OrthotropicPlateMaterial doubledThickness {
        spruce.youngLongitudinalPa, spruce.youngTransversePa,
        spruce.shearInPlanePa, spruce.poissonLongitudinalTransverse, 0.02
    };
    OrthotropicPlateBendingRigidity d2 {};
    require(doubledThickness.calculateBendingRigidity(d2),
        "doubled-thickness spruce material must be stable");
    const auto scale = d2.d11NewtonMetres / d.d11NewtonMetres;
    require(std::abs(scale - 8.0) < 2.0e-13
        && std::abs(d2.d22NewtonMetres / d.d22NewtonMetres - 8.0) < 2.0e-13
        && std::abs(d2.d66NewtonMetres / d.d66NewtonMetres - 8.0) < 2.0e-13,
        "plate bending rigidities must scale with thickness cubed");
    require(std::abs(d2.kirchhoffMixedCouplingRatio
        - d.kirchhoffMixedCouplingRatio) < 2.0e-14,
        "dimensionless mixed coupling ratio must be thickness independent");

    // Isotropic limit: D11=D22=D and D12+2D66=D.
    constexpr double young = 10.0e9;
    constexpr double poisson = 0.25;
    const OrthotropicPlateMaterial isotropic {
        young, young, young / (2.0 * (1.0 + poisson)), poisson, 0.012
    };
    OrthotropicPlateBendingRigidity iso {};
    require(isotropic.calculateBendingRigidity(iso),
        "isotropic limiting material must be stable");
    require(std::abs(iso.d11NewtonMetres - iso.d22NewtonMetres)
        < 1.0e-12 * iso.d11NewtonMetres,
        "isotropic bending rigidities must be equal");
    require(std::abs(iso.kirchhoffMixedCouplingRatio - 1.0) < 2.0e-14,
        "isotropic mixed bending ratio must equal one");

    // Material-axis rotation must preserve the complete tensor and expose
    // non-zero extension/bending cross-coupling at a generic grain angle.
    OrthotropicPlateBendingRigidity aligned {}, quarterTurn {}, diagonal {};
    require(d.rotated(0.0, aligned), "zero-angle tensor rotation must succeed");
    require(std::abs(aligned.d11NewtonMetres - d.d11NewtonMetres)
        < 2.0e-14 * d.d11NewtonMetres
        && std::abs(aligned.d22NewtonMetres - d.d22NewtonMetres)
        < 2.0e-14 * d.d22NewtonMetres
        && std::abs(aligned.d16NewtonMetres) < 1.0e-14
        && std::abs(aligned.d26NewtonMetres) < 1.0e-14,
        "zero-angle rotation must reproduce principal-axis rigidity");
    require(d.rotated(1.57079632679489661923, quarterTurn),
        "quarter-turn tensor rotation must succeed");
    require(std::abs(quarterTurn.d11NewtonMetres - d.d22NewtonMetres)
        < 2.0e-13 * d.d22NewtonMetres
        && std::abs(quarterTurn.d22NewtonMetres - d.d11NewtonMetres)
        < 2.0e-13 * d.d11NewtonMetres,
        "quarter-turn must exchange longitudinal and transverse bending axes");
    require(d.rotated(0.52359877559829887308, diagonal),
        "oblique material-axis rotation must succeed");
    require(std::abs(diagonal.d16NewtonMetres) > 0.0
        && std::abs(diagonal.d26NewtonMetres) > 0.0,
        "oblique grain orientation must generate D16/D26 coupling");
    OrthotropicPlateBendingRigidity isoRotated {};
    require(iso.rotated(0.37, isoRotated),
        "isotropic tensor rotation must succeed");
    require(std::abs(isoRotated.d11NewtonMetres - iso.d11NewtonMetres)
        < 2.0e-13 * iso.d11NewtonMetres
        && std::abs(isoRotated.d22NewtonMetres - iso.d22NewtonMetres)
        < 2.0e-13 * iso.d22NewtonMetres
        && std::abs(isoRotated.d12NewtonMetres - iso.d12NewtonMetres)
        < 2.0e-13 * iso.d12NewtonMetres
        && std::abs(isoRotated.d66NewtonMetres - iso.d66NewtonMetres)
        < 2.0e-13 * iso.d66NewtonMetres
        && std::abs(isoRotated.d16NewtonMetres) < 2.0e-13 * iso.d11NewtonMetres
        && std::abs(isoRotated.d26NewtonMetres) < 2.0e-13 * iso.d11NewtonMetres,
        "isotropic bending tensor must be invariant under rotation");


    // The grain direction is an axis, not an arrow: pi rotation must preserve
    // the complete tensor. A quarter-turn equals swapping principal axes.
    const auto sameBendingTensor = [](const OrthotropicPlateBendingRigidity& a,
                                      const OrthotropicPlateBendingRigidity& b)
    {
        const auto scale = std::max({1.0, std::abs(a.d11NewtonMetres),
            std::abs(a.d22NewtonMetres), std::abs(a.d66NewtonMetres)});
        const auto close = [scale](double x, double y)
        {
            return std::abs(x - y) <= 4.0e-13 * scale;
        };
        return close(a.d11NewtonMetres, b.d11NewtonMetres)
            && close(a.d22NewtonMetres, b.d22NewtonMetres)
            && close(a.d12NewtonMetres, b.d12NewtonMetres)
            && close(a.d16NewtonMetres, b.d16NewtonMetres)
            && close(a.d26NewtonMetres, b.d26NewtonMetres)
            && close(a.d66NewtonMetres, b.d66NewtonMetres)
            && close(a.kirchhoffMixedNewtonMetres, b.kirchhoffMixedNewtonMetres)
            && close(a.kirchhoffMixedCouplingRatio, b.kirchhoffMixedCouplingRatio);
    };

    constexpr double obliqueAngle = 0.37;
    constexpr double halfTurn = 3.14159265358979323846;
    constexpr double quarterTurnAngle = 1.57079632679489661923;
    OrthotropicPlateBendingRigidity oblique {}, grainAxisReversed {};
    require(d.rotated(obliqueAngle, oblique)
        && d.rotated(obliqueAngle + halfTurn, grainAxisReversed),
        "oblique and half-turn material rotations must succeed");
    require(sameBendingTensor(oblique, grainAxisReversed),
        "orthotropic grain-axis rotation must be pi-periodic for all D terms");

    OrthotropicPlateBendingRigidity swappedPrincipal {};
    swappedPrincipal.d11NewtonMetres = d.d22NewtonMetres;
    swappedPrincipal.d22NewtonMetres = d.d11NewtonMetres;
    swappedPrincipal.d12NewtonMetres = d.d12NewtonMetres;
    swappedPrincipal.d66NewtonMetres = d.d66NewtonMetres;
    OrthotropicPlateBendingRigidity quarterTurned {}, swappedAndRotated {};
    require(d.rotated(obliqueAngle + quarterTurnAngle, quarterTurned)
        && swappedPrincipal.rotated(obliqueAngle, swappedAndRotated),
        "quarter-turn and swapped-principal material rotations must succeed");
    require(sameBendingTensor(quarterTurned, swappedAndRotated),
        "90-degree axis exchange must preserve all rotated D11/D22/D12/D16/D26/D66 terms");

    auto invalid = spruce;
    invalid.thicknessMetres = 0.0;
    require(!invalid.calculateBendingRigidity(d),
        "zero thickness must be rejected");
    invalid = spruce;
    invalid.shearInPlanePa = -1.0;
    require(!invalid.calculateBendingRigidity(d),
        "negative shear modulus must be rejected");
    invalid = spruce;
    invalid.poissonLongitudinalTransverse = 1.0;
    require(!invalid.calculateBendingRigidity(d),
        "non-admissible Poisson ratio must be rejected");

    std::cout << "Orthotropic plate material diagnostic: reciprocal plane-stress "
        << "constants, D11/D22/D12/D66, thickness scaling, isotropic limit and "
        << "grain-axis pi periodicity, quarter-turn tensor covariance and invalid inputs passed.\n";
    return 0;
}
