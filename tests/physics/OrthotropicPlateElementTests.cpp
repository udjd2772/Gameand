#include "OrthotropicKirchhoffPlateElement.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdlib>
#include <iostream>
#include <limits>
using namespace gameand::physics;
namespace {
constexpr std::size_t n = OrthotropicKirchhoffPlateElement::dofCount;
using Vector = std::array<double, n>;
using Matrix = OrthotropicKirchhoffPlateElement::Matrix;
void require(bool ok, const char* message) {
    if (!ok) { std::cerr << "FAILED: " << message << '\n'; std::exit(1); }
}
double quadratic(const Matrix& a, const Vector& q) {
    double v=0.0;
    for (std::size_t i=0;i<n;++i) for (std::size_t j=0;j<n;++j)
        v += q[i]*a[i*n+j]*q[j];
    return v;
}
double asymmetry(const Matrix& a) {
    double v=0.0;
    for (std::size_t i=0;i<n;++i) for (std::size_t j=0;j<n;++j)
        v=std::max(v,std::abs(a[i*n+j]-a[j*n+i]));
    return v;
}
}
int main() {
    const OrthotropicPlateMaterial mat {15.8e9,0.85e9,0.84e9,0.3,0.01};
    OrthotropicPlateBendingRigidity d {};
    require(mat.calculateBendingRigidity(d),"spruce material must be admissible");
    constexpr double lx=0.42, ly=0.31, rhoA=7.0;
    constexpr std::array<std::array<double,2>,4> xy {{
        {{0.0,0.0}},{{lx,0.0}},{{0.0,ly}},{{lx,ly}}
    }};
    Matrix k {},m {};
    require(OrthotropicKirchhoffPlateElement::calculate(lx,ly,rhoA,d,k,m),
        "valid element must assemble");
    require(asymmetry(k)<1.0e-9 && asymmetry(m)<1.0e-12,
        "stiffness and consistent mass must be symmetric");
    Vector translation {},tiltX {},tiltY {};
    for (std::size_t node=0;node<4;++node) {
        const auto x=xy[node][0], y=xy[node][1];
        translation[node*4]=1.0;
        tiltX[node*4]=x; tiltX[node*4+1]=1.0;
        tiltY[node*4]=y; tiltY[node*4+2]=1.0;
    }
    require(std::abs(quadratic(k,translation))<1.0e-9
        && std::abs(quadratic(k,tiltX))<1.0e-8
        && std::abs(quadratic(k,tiltY))<1.0e-8,
        "rigid transverse displacement and tilts must have zero bending energy");

    constexpr double kx=0.7, ky=-0.35, kxy=0.22;
    Vector patch {};
    for (std::size_t node=0;node<4;++node) {
        const auto x=xy[node][0], y=xy[node][1];
        patch[node*4]=0.5*kx*x*x+0.5*ky*y*y+kxy*x*y;
        patch[node*4+1]=kx*x+kxy*y;
        patch[node*4+2]=ky*y+kxy*x;
        patch[node*4+3]=kxy;
    }
    const auto expected=lx*ly*(d.d11NewtonMetres*kx*kx
        +2.0*d.d12NewtonMetres*kx*ky+d.d22NewtonMetres*ky*ky
        +4.0*d.d66NewtonMetres*kxy*kxy);
    require(std::abs(quadratic(k,patch)-expected)
        <2.0e-11*std::max(1.0,std::abs(expected)),
        "constant-curvature patch must reproduce orthotropic plate energy");
    require(std::abs(quadratic(m,translation)-rhoA*lx*ly)<2.0e-12,
        "consistent mass must conserve areal mass");


    OrthotropicPlateBendingRigidity rotated {};
    require(d.rotated(0.41, rotated),
        "obliquely rotated orthotropic rigidity must be admissible");
    Matrix rotatedK {}, rotatedM {};
    require(OrthotropicKirchhoffPlateElement::calculate(
        lx,ly,rhoA,rotated,rotatedK,rotatedM),
        "element must assemble full rotated D16/D26 tensor");
    const auto rotatedExpected=lx*ly*(rotated.d11NewtonMetres*kx*kx
        +2.0*rotated.d12NewtonMetres*kx*ky
        +rotated.d22NewtonMetres*ky*ky
        +4.0*rotated.d16NewtonMetres*kx*kxy
        +4.0*rotated.d26NewtonMetres*ky*kxy
        +4.0*rotated.d66NewtonMetres*kxy*kxy);
    require(std::abs(quadratic(rotatedK,patch)-rotatedExpected)
        <2.0e-11*std::max(1.0,std::abs(rotatedExpected)),
        "rotated constant-curvature patch must include D16/D26 coupling");


    Matrix geometric {};
    constexpr double nxx=1800.0, nyy=900.0, nxy=125.0;
    require(OrthotropicKirchhoffPlateElement::calculateGeometricStiffness(
        lx,ly,nxx,nyy,nxy,geometric),
        "finite in-plane prestress must assemble geometric stiffness");
    require(asymmetry(geometric)<1.0e-12,
        "geometric stiffness must be symmetric");
    require(std::abs(quadratic(geometric,tiltX)-nxx*lx*ly)
        <2.0e-12*nxx*lx*ly,
        "uniform x slope must recover x membrane-resultant energy");
    require(std::abs(quadratic(geometric,tiltY)-nyy*lx*ly)
        <2.0e-12*nyy*lx*ly,
        "uniform y slope must recover y membrane-resultant energy");
    Vector biaxialSlope {};
    for (std::size_t node=0;node<4;++node) {
        biaxialSlope[node*4]=xy[node][0]+xy[node][1];
        biaxialSlope[node*4+1]=1.0;
        biaxialSlope[node*4+2]=1.0;
    }
    const auto expectedPrestress=lx*ly*(nxx+nyy+2.0*nxy);
    require(std::abs(quadratic(geometric,biaxialSlope)-expectedPrestress)
        <2.0e-12*expectedPrestress,
        "in-plane shear prestress must contribute reciprocal cross-gradient energy");
    require(OrthotropicKirchhoffPlateElement::calculateGeometricStiffness(
        lx,ly,0.0,0.0,0.0,geometric)
        && std::all_of(geometric.begin(),geometric.end(),
            [](double value){return value==0.0;}),
        "zero membrane stress must produce exactly zero geometric stiffness");
    require(!OrthotropicKirchhoffPlateElement::calculateGeometricStiffness(
        lx,ly,std::numeric_limits<double>::infinity(),0.0,0.0,geometric),
        "non-finite membrane stress must be rejected");

    auto bad=d; bad.d66NewtonMetres=0.0;
    Matrix unusedK {},unusedM {};
    require(!OrthotropicKirchhoffPlateElement::calculate(
        lx,ly,rhoA,bad,unusedK,unusedM),"invalid stiffness must be rejected");
    require(!OrthotropicKirchhoffPlateElement::calculate(
        0.0,ly,rhoA,d,unusedK,unusedM),"zero element length must be rejected");
    require(!OrthotropicKirchhoffPlateElement::calculate(
        lx,ly,-rhoA,d,unusedK,unusedM),"negative areal density must be rejected");
    std::cout << "Orthotropic Kirchhoff plate element: symmetric 16x16 stiffness/mass, "
        << "rigid fields, constant-curvature patch and mass conservation passed.\n";
}
