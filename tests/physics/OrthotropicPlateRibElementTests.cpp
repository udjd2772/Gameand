#include "OrthotropicPlateRibElement.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdlib>
#include <iostream>
using namespace gameand::physics;
namespace {
void require(bool ok, const char* message) {
    if (!ok) { std::cerr << "FAILED: " << message << '\\n'; std::exit(1); }
}
double quadratic(const OrthotropicPlateRibElement::Matrix& a,
                 const std::array<double,4>& q) {
    double result=0.0;
    for (std::size_t i=0;i<4;++i) for (std::size_t j=0;j<4;++j)
        result+=q[i]*a[i*4+j]*q[j];
    return result;
}
}
int main() {
    constexpr double length=0.18, young=11.0e9, secondMoment=2.4e-10;
    constexpr double area=1.2e-4, density=430.0;
    OrthotropicPlateRibElement::Matrix k{},m{};
    require(OrthotropicPlateRibElement::calculate(length,young,secondMoment,
        area,density,k,m),"physical rib section must assemble");
    double mass=0.0;
    for (std::size_t i=0;i<4;++i) for (std::size_t j=0;j<4;++j) {
        require(std::abs(k[i*4+j]-k[j*4+i])<1.0e-12*std::max(1.0,std::abs(k[i*4+j])),
            "rib stiffness must be symmetric");
        require(std::abs(m[i*4+j]-m[j*4+i])<1.0e-12*std::max(1.0,std::abs(m[i*4+j])),
            "consistent rib mass must be symmetric");
    }
    const std::array<double,4> translation{1.0,0.0,1.0,0.0};
    const std::array<double,4> rigidRotation{0.0,1.0,length,1.0};
    require(std::abs(quadratic(k,translation))<1.0e-10,
        "rigid transverse translation must have zero bending energy");
    require(std::abs(quadratic(k,rigidRotation))<1.0e-8,
        "rigid-body rotation must have zero bending energy");
    const std::array<double,4> unitTranslation{1.0,0.0,1.0,0.0};
    mass=quadratic(m,unitTranslation);
    require(std::abs(mass-density*area*length)<2.0e-13,
        "consistent beam mass must conserve rib mass");
    require(quadratic(k,{0.0,0.0,1.0,0.0})>0.0,
        "relative transverse displacement must store positive bending energy");
    OrthotropicPlateRibElement::Matrix badK{},badM{};
    require(!OrthotropicPlateRibElement::calculate(0.0,young,secondMoment,
        area,density,badK,badM),"zero rib span must be rejected");
    require(!OrthotropicPlateRibElement::calculate(length,young,0.0,
        area,density,badK,badM),"zero section second moment must be rejected");
    std::cout << "Orthotropic soundboard rib element: Euler-Bernoulli stiffness, "
        << "consistent mass, rigid modes and mass conservation passed.\\n";
}
