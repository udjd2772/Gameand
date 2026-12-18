#include "OrthotropicPlateEdgeFoundation.h"
#include "SparsePlateMatrixOperations.h"
#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <iostream>
#include <limits>
#include <vector>
using namespace gameand::physics;
namespace {
void require(bool ok,const char*msg){if(!ok){std::cerr<<"FAILED: "<<msg<<'\n';std::exit(1);}}
double energy(const SparsePlateMatrixCsr&a,const std::vector<double>&q){std::vector<double>y;require(a.multiply(q,y),"CSR product");double v=0;for(std::size_t i=0;i<q.size();++i)v+=q[i]*y[i];return v;}
double asym(const SparsePlateMatrixCsr&a){double v=0;for(std::size_t i=0;i<a.dimension;++i)for(std::size_t j=0;j<a.dimension;++j)v=std::max(v,std::abs(a.coefficient(i,j)-a.coefficient(j,i)));return v;}
}
int main(){
 constexpr std::size_t nx=2,ny=1,npx=3,dim=24;constexpr double lx=.60,ly=.20,kw=1200,kr=.75;
 SparsePlateMatrixCsr edgeK;require(OrthotropicPlateEdgeFoundation::assemble(nx,ny,lx,ly,kw,kr,edgeK),"valid support assembly");
 require(edgeK.dimension==dim&&edgeK.nonzeroCount()>0,"global support coordinates");require(asym(edgeK)<1e-12,"symmetric edge stiffness");
 std::vector<double>q(dim,0);for(std::size_t n=0;n<dim/4;++n)q[n*4]=1;
 const auto expected=kw*2*(lx+ly);require(std::abs(energy(edgeK,q)-expected)<2e-12*expected,"uniform displacement perimeter energy");
 std::fill(q.begin(),q.end(),0);for(std::size_t y=0;y<=ny;++y)for(std::size_t x=0;x<=nx;++x){const auto d=(x+npx*y)*4;const auto px=lx*static_cast<double>(x)/nx;q[d]=px;q[d+1]=1;}
 const auto expectedTilt=kw*(2*lx*lx*lx/3+ly*lx*lx)+kr*2*ly;
 require(std::abs(energy(edgeK,q)-expectedTilt)<3e-12*std::max(1.0,expectedTilt),"affine tilt exact edge energy");
 SparsePlateMatrixCsr zero;require(OrthotropicPlateEdgeFoundation::assemble(nx,ny,lx,ly,0,0,zero)&&zero.dimension==dim&&zero.nonzeroCount()==0,"zero foundation");
 require(!OrthotropicPlateEdgeFoundation::assemble(nx,ny,lx,ly,-1,kr,zero)&&zero.dimension==0,"negative coefficient rejected and output cleared");
 require(!OrthotropicPlateEdgeFoundation::assemble(nx,ny,lx,ly,kw,std::numeric_limits<double>::infinity(),zero)&&zero.dimension==0,"infinite coefficient rejected and output cleared");
 // Failed assembly deliberately clears its output. Recreate the dimensioned
 // zero operator before using it as the additive identity below.
 require(OrthotropicPlateEdgeFoundation::assemble(nx,ny,lx,ly,0,0,zero)
     &&zero.dimension==dim&&zero.nonzeroCount()==0,"rebuild dimensioned zero foundation after rejected inputs");
 const OrthotropicPlateMaterial material{15.8e9,.85e9,.84e9,.3,.01};
 OrthotropicPlateBendingRigidity rigidity{};require(material.calculateBendingRigidity(rigidity),"plate rigidity");
 SparsePlateMatrixCsr plateK,plateM,combinedK,combinedM;
 require(StructuredOrthotropicPlateMesh::assemble(nx,ny,lx,ly,8.3,rigidity,plateK,plateM),"plate K/M assembly");
 require(SparsePlateMatrixOperations::add(plateK,edgeK,combinedK),"K plus boundary foundation");
 require(SparsePlateMatrixOperations::add(plateM,zero,combinedM),"M plus zero must be valid");
 require(SparsePlateMatrixOperations::valid(combinedK)&&SparsePlateMatrixOperations::valid(combinedM),"combined matrices retain valid CSR structure");
 for(std::size_t i=0;i<dim;++i)for(std::size_t j=0;j<dim;++j){
  require(std::abs(combinedK.coefficient(i,j)-plateK.coefficient(i,j)-edgeK.coefficient(i,j))<2e-12*std::max(1.0,std::abs(combinedK.coefficient(i,j))),"combined stiffness equals Kplate plus Kedge");
  require(combinedM.coefficient(i,j)==plateM.coefficient(i,j),"mass matrix remains exactly unchanged");
 }
 require(asym(combinedK)<1e-8,"combined stiffness remains symmetric");
 require(SparsePlateMatrixOperations::add(plateK,zero,combinedK),"same-dimension addition accepted");
 auto malformed=plateK;malformed.columnIndices[0]=dim;
 require(!SparsePlateMatrixOperations::add(malformed,edgeK,combinedK)&&combinedK.dimension==0,"malformed CSR rejected and output cleared");
 auto wrongDimension=zero;wrongDimension.dimension++;
 require(!SparsePlateMatrixOperations::add(plateK,wrongDimension,combinedK),"dimension mismatch rejected");
 // Asymmetric rim support: only the left edge is compliant. A rigid
 // translation must therefore see exactly the left-edge integrated stiffness.
 OrthotropicPlateEdgeFoundation::BoundarySet asymmetric{};
 asymmetric.left = {kw, kr};
 require(OrthotropicPlateEdgeFoundation::assemble(nx,ny,lx,ly,asymmetric,edgeK),
     "asymmetric edge support assembly");
 std::fill(q.begin(),q.end(),0.0);
 for(std::size_t n=0;n<dim/4;++n) q[n*4]=1.0;
 require(std::abs(energy(edgeK,q)-kw*ly)<2e-12*kw*ly,
     "only selected edge contributes transverse support energy");
 // Rotational support is independently selectable and has no translation energy.
 asymmetric.left = {0.0, kr};
 require(OrthotropicPlateEdgeFoundation::assemble(nx,ny,lx,ly,asymmetric,edgeK),
     "rotation-only edge support assembly");
 std::fill(q.begin(),q.end(),0.0);
 for(std::size_t n=0;n<dim/4;++n) q[n*4]=1.0;
 require(std::abs(energy(edgeK,q))<1e-14,
     "rotation-only support does not penalize rigid translation");
 asymmetric.right.transverseNPerSquareMetre = -1.0;
 require(!OrthotropicPlateEdgeFoundation::assemble(nx,ny,lx,ly,asymmetric,edgeK)
     && edgeK.dimension==0, "negative individual edge support rejected");
 std::cout<<"Edge foundation and sparse K/M assembly: line energies, symmetric CSR merge, unchanged mass and malformed-input rejection passed.\n";
}
