#include "OrthotropicPlateMesh.h"
#include "SparsePlateConstraints.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdlib>
#include <iostream>
#include <limits>
#include <vector>
using namespace gameand::physics;
namespace {
void require(bool ok, const char* message) {
    if (!ok) { std::cerr << "FAILED: " << message << '\n'; std::exit(1); }
}
double maxAbs(const std::vector<double>& a) {
    double v=0.0; for (const auto x:a) v=std::max(v,std::abs(x)); return v;
}
void compareDense(const SparsePlateMatrixCsr& sparse,
    const std::vector<double>& dense, std::size_t n, const char* message) {
    double error=0.0, scale=1.0;
    for (std::size_t i=0;i<n;++i) for (std::size_t j=0;j<n;++j) {
        error=std::max(error,std::abs(sparse.coefficient(i,j)-dense[i*n+j]));
        scale=std::max(scale,std::abs(dense[i*n+j]));
    }
    require(error <= 2.0e-12*scale,message);
}
}
int main() {
    const OrthotropicPlateMaterial material {15.8e9,0.85e9,0.84e9,0.3,0.01};
    OrthotropicPlateBendingRigidity d {};
    require(material.calculateBendingRigidity(d),"material must be admissible");

    constexpr std::size_t nx=2, ny=1, nodesX=nx+1, dimension=4*nodesX*(ny+1);
    constexpr double lx=0.60, ly=0.20, rhoA=8.3;
    SparsePlateMatrixCsr k,m;
    require(StructuredOrthotropicPlateMesh::assemble(
        nx,ny,lx,ly,rhoA,d,k,m),"2x1 structured mesh must assemble");
    require(k.dimension==dimension && m.dimension==dimension,
        "global matrices must expose four DOFs per mesh node");
    require(k.nonzeroCount()>0 && m.nonzeroCount()>0,
        "global sparse matrices must contain assembled entries");

    std::vector<double> denseK(dimension*dimension,0.0);
    std::vector<double> denseM(dimension*dimension,0.0);
    const auto dx=lx/static_cast<double>(nx), dy=ly/static_cast<double>(ny);
    for (std::size_t ey=0;ey<ny;++ey) for (std::size_t ex=0;ex<nx;++ex) {
        OrthotropicKirchhoffPlateElement::Matrix localK{},localM{};
        require(OrthotropicKirchhoffPlateElement::calculate(
            dx,dy,rhoA,d,localK,localM),"reference local element must assemble");
        const std::size_t nodes[4] {
            ex+nodesX*ey,(ex+1)+nodesX*ey,
            ex+nodesX*(ey+1),(ex+1)+nodesX*(ey+1)
        };
        std::size_t dofs[16]{};
        for (std::size_t a=0;a<16;++a) dofs[a]=nodes[a/4]*4+a%4;
        for (std::size_t a=0;a<16;++a) for (std::size_t b=0;b<16;++b) {
            denseK[dofs[a]*dimension+dofs[b]]+=localK[a*16+b];
            denseM[dofs[a]*dimension+dofs[b]]+=localM[a*16+b];
        }
    }
    compareDense(k,denseK,dimension,"sparse stiffness must match independent dense assembly");
    compareDense(m,denseM,dimension,"sparse mass must match independent dense assembly");

    std::vector<double> x(dimension), ky, my;
    for (std::size_t i=0;i<dimension;++i)
        x[i]=std::sin(0.37*static_cast<double>(i+1));
    require(k.multiply(x,ky) && m.multiply(x,my),
        "CSR matrix-vector products must accept a dimension-matched vector");
    for (std::size_t i=0;i<dimension;++i) {
        double refK=0.0,refM=0.0;
        for (std::size_t j=0;j<dimension;++j) {
            refK+=denseK[i*dimension+j]*x[j];
            refM+=denseM[i*dimension+j]*x[j];
        }
        require(std::abs(ky[i]-refK)<2.0e-11*std::max(1.0,std::abs(refK)),
            "stiffness CSR product must match dense reference");
        require(std::abs(my[i]-refM)<2.0e-12*std::max(1.0,std::abs(refM)),
            "mass CSR product must match dense reference");
    }

    std::vector<double> rigidTranslation(dimension,0.0), massTimesOne;
    for (std::size_t node=0;node<dimension/4;++node)
        rigidTranslation[node*4]=1.0;
    require(m.multiply(rigidTranslation,massTimesOne),
        "mass matrix must multiply the rigid translation vector");
    double totalMass=0.0;
    for (std::size_t i=0;i<dimension;i+=4)
        totalMass+=massTimesOne[i];
    require(std::abs(totalMass-rhoA*lx*ly)<2.0e-12,
        "assembled consistent mass must conserve total areal mass");

    // Each element may have its own grain/material-axis orientation.
    const std::vector<double> grainAngles {0.0, 0.41};
    SparsePlateMatrixCsr rotatedK,rotatedM;
    require(StructuredOrthotropicPlateMesh::assemble(
        nx,ny,lx,ly,rhoA,d,rotatedK,rotatedM,grainAngles),
        "per-element grain orientations must assemble");
    std::vector<double> expectedRotatedK(dimension*dimension,0.0);
    std::vector<double> expectedRotatedM(dimension*dimension,0.0);
    for (std::size_t ex=0;ex<nx;++ex) {
        OrthotropicPlateBendingRigidity elementD {};
        require(d.rotated(grainAngles[ex],elementD),
            "reference element orientation must be admissible");
        OrthotropicKirchhoffPlateElement::Matrix localK{},localM{};
        require(OrthotropicKirchhoffPlateElement::calculate(
            dx,dy,rhoA,elementD,localK,localM),
            "reference rotated element must assemble");
        const std::size_t nodes[4] {ex,ex+1,nodesX+ex,nodesX+ex+1};
        std::size_t dofs[16]{};
        for (std::size_t a=0;a<16;++a) dofs[a]=nodes[a/4]*4+a%4;
        for (std::size_t a=0;a<16;++a) for (std::size_t b=0;b<16;++b) {
            expectedRotatedK[dofs[a]*dimension+dofs[b]]+=localK[a*16+b];
            expectedRotatedM[dofs[a]*dimension+dofs[b]]+=localM[a*16+b];
        }
    }
    compareDense(rotatedK,expectedRotatedK,dimension,
        "per-element oriented CSR stiffness must match independent dense assembly");
    compareDense(rotatedM,expectedRotatedM,dimension,
        "material orientation must not alter the consistent mass matrix");

    // Isotropic plates have no preferred material direction. Rotate the local
    // material axes independently in each element and compare the full global
    // stiffness and consistent-mass matrices against the unrotated reference.
    constexpr double isotropicYoung = 10.0e9;
    constexpr double isotropicPoisson = 0.25;
    const OrthotropicPlateMaterial isotropicMaterial {
        isotropicYoung, isotropicYoung,
        isotropicYoung / (2.0 * (1.0 + isotropicPoisson)),
        isotropicPoisson, 0.012
    };
    OrthotropicPlateBendingRigidity isotropicRigidity {};
    require(isotropicMaterial.calculateBendingRigidity(isotropicRigidity),
        "isotropic plate material must be admissible for mesh covariance");
    SparsePlateMatrixCsr isotropicK, isotropicM;
    SparsePlateMatrixCsr isotropicRotatedK, isotropicRotatedM;
    require(StructuredOrthotropicPlateMesh::assemble(
        nx,ny,lx,ly,rhoA,isotropicRigidity,isotropicK,isotropicM),
        "unrotated isotropic plate operators must assemble");
    const std::vector<double> isotropicAngles {0.37, -0.62};
    require(StructuredOrthotropicPlateMesh::assemble(
        nx,ny,lx,ly,rhoA,isotropicRigidity,
        isotropicRotatedK,isotropicRotatedM,isotropicAngles),
        "element-wise rotated isotropic plate operators must assemble");
    std::vector<double> isotropicDenseK(dimension * dimension, 0.0);
    std::vector<double> isotropicDenseM(dimension * dimension, 0.0);
    for (std::size_t row = 0; row < dimension; ++row)
        for (std::size_t column = 0; column < dimension; ++column)
        {
            isotropicDenseK[row * dimension + column]
                = isotropicK.coefficient(row, column);
            isotropicDenseM[row * dimension + column]
                = isotropicM.coefficient(row, column);
        }
    compareDense(isotropicRotatedK, isotropicDenseK, dimension,
        "isotropic global stiffness must be invariant under independent element-axis rotations");
    compareDense(isotropicRotatedM, isotropicDenseM, dimension,
        "isotropic global consistent mass must be invariant under material-axis rotations");

    SparsePlateMatrixCsr invalidK,invalidM;
    require(!StructuredOrthotropicPlateMesh::assemble(
        nx,ny,lx,ly,rhoA,d,invalidK,invalidM,std::vector<double>{0.0}),
        "orientation array with wrong element count must be rejected");
    require(!StructuredOrthotropicPlateMesh::assemble(
        nx,ny,lx,ly,rhoA,d,invalidK,invalidM,
        std::vector<double>{0.0,std::numeric_limits<double>::quiet_NaN()}),
        "non-finite per-element grain angle must be rejected");

    // Element-wise membrane resultants must contribute to the assembled
    // tangent stiffness while leaving the consistent mass operator unchanged.
    const std::vector<std::array<double, 3>> membrane {
        {1.20e5, 0.80e5, 0.25e5},
        {-0.40e5, 0.30e5, -0.15e5}
    };
    SparsePlateMatrixCsr prestressedK, prestressedM;
    require(StructuredOrthotropicPlateMesh::assemble(
        nx,ny,lx,ly,rhoA,d,prestressedK,prestressedM,{},membrane),
        "element-wise membrane prestress must assemble into global tangent stiffness");
    std::vector<double> expectedPrestressedK(dimension*dimension,0.0);
    for (std::size_t ex=0;ex<nx;++ex) {
        OrthotropicKirchhoffPlateElement::Matrix localK{},localM{},localG{};
        require(OrthotropicKirchhoffPlateElement::calculate(
            dx,dy,rhoA,d,localK,localM),
            "reference unprestressed element must assemble");
        require(OrthotropicKirchhoffPlateElement::calculateGeometricStiffness(
            dx,dy,membrane[ex][0],membrane[ex][1],membrane[ex][2],localG),
            "reference geometric stiffness must assemble");
        const std::size_t nodes[4] {ex,ex+1,nodesX+ex,nodesX+ex+1};
        std::size_t dofs[16]{};
        for (std::size_t a=0;a<16;++a) dofs[a]=nodes[a/4]*4+a%4;
        for (std::size_t a=0;a<16;++a) for (std::size_t b=0;b<16;++b)
            expectedPrestressedK[dofs[a]*dimension+dofs[b]]+=
                localK[a*16+b]+localG[a*16+b];
    }
    compareDense(prestressedK,expectedPrestressedK,dimension,
        "global prestressed stiffness must match independent element-by-element dense assembly");
    compareDense(prestressedM,denseM,dimension,
        "membrane prestress must not alter the consistent mass matrix");
    bool prestressChangedStiffness=false;
    for (std::size_t i=0;i<dimension;++i)
        for (std::size_t j=0;j<dimension;++j) {
            require(std::abs(prestressedK.coefficient(i,j)
                -prestressedK.coefficient(j,i))<2.0e-9,
                "assembled prestressed tangent stiffness must remain symmetric");
            if (std::abs(prestressedK.coefficient(i,j)-k.coefficient(i,j))>1.0e-8)
                prestressChangedStiffness=true;
        }
    require(prestressChangedStiffness,
        "nonzero membrane resultants must change the global tangent stiffness");
    require(!StructuredOrthotropicPlateMesh::assemble(
        nx,ny,lx,ly,rhoA,d,invalidK,invalidM,{},std::vector<std::array<double,3>>{{1,2,3}}),
        "membrane-resultant array with wrong element count must be rejected");
    require(!StructuredOrthotropicPlateMesh::assemble(
        nx,ny,lx,ly,rhoA,d,invalidK,invalidM,{},
        std::vector<std::array<double,3>>{{1,2,3},
            {1,std::numeric_limits<double>::quiet_NaN(),0}}),
        "non-finite membrane resultant must be rejected");

    require(!StructuredOrthotropicPlateMesh::assemble(
        0,ny,lx,ly,rhoA,d,invalidK,invalidM),
        "zero element count must be rejected");
    require(!StructuredOrthotropicPlateMesh::assemble(
        nx,ny,lx,ly,0.0,d,invalidK,invalidM),
        "invalid density must be rejected by the element assembler");


    SparsePlateConstraintReduction reduction;
    SparsePlateMatrixCsr reducedK,reducedM;
    const std::vector<std::size_t> fixedDofs {0, 1, 2, 3, 0, dimension-1};
    require(reduction.apply(k,m,fixedDofs,reducedK,reducedM),
        "homogeneous fixed-DOF reduction must succeed");
    require(reducedK.dimension==dimension-5 && reducedM.dimension==dimension-5,
        "duplicate fixed coordinates must be removed exactly once");
    require(reduction.freeDofIndices.size()==dimension-5,
        "reduction must retain the original coordinate map");
    for (std::size_t i=0;i<reduction.freeDofIndices.size();++i)
        for (std::size_t j=0;j<reduction.freeDofIndices.size();++j) {
            const auto oi=reduction.freeDofIndices[i];
            const auto oj=reduction.freeDofIndices[j];
            require(std::abs(reducedK.coefficient(i,j)-k.coefficient(oi,oj))<1.0e-12,
                "reduced stiffness must be the exact free-free principal submatrix");
            require(std::abs(reducedM.coefficient(i,j)-m.coefficient(oi,oj))<1.0e-14,
                "reduced mass must be the exact free-free principal submatrix");
        }
    require(!reduction.apply(k,m,{dimension},reducedK,reducedM),
        "out-of-range fixed coordinate must be rejected");
    require(reducedK.dimension==0 && reducedM.dimension==0,
        "failed reduction must not leave partial matrices");
    require(!reduction.apply(k,SparsePlateMatrixCsr{}, {},reducedK,reducedM),
        "mismatched generalized matrix pair must be rejected");

    std::cout << "Structured orthotropic plate mesh: sparse CSR assembly, dense-reference "
        << "equivalence, matrix-vector products, mass conservation and isotropic "
        << "element-axis rotation invariance passed.\n";
}
