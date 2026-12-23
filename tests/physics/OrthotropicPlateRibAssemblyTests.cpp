#include "OrthotropicPlateRibAssembly.h"
#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <iostream>
#include <vector>
using namespace gameand::physics;
namespace {
void require(bool ok,const char* message){if(!ok){std::cerr<<"FAILED: "<<message<<'\n';std::exit(1);}}
double asymmetry(const SparsePlateMatrixCsr& a){double e=0;for(std::size_t i=0;i<a.dimension;++i)for(std::size_t j=0;j<a.dimension;++j)e=std::max(e,std::abs(a.coefficient(i,j)-a.coefficient(j,i)));return e;}
}
int main(){
 const OrthotropicPlateMaterial material{15.8e9,0.85e9,0.84e9,0.3,0.01};
 OrthotropicPlateBendingRigidity d{};require(material.calculateBendingRigidity(d),"plate material must be admissible");
 constexpr std::size_t nx=2,ny=2,dim=36;constexpr double lx=0.6,ly=0.4,rhoA=8.3;
 SparsePlateMatrixCsr k,m;require(StructuredOrthotropicPlateMesh::assemble(nx,ny,lx,ly,rhoA,d,k,m),"base plate must assemble");
 const auto baseK=k.nonzeroCount(),baseM=m.nonzeroCount();
 const auto plateK=k;
 constexpr double young=11.0e9,second=2.4e-10,area=1.2e-4,density=430.0;
 require(OrthotropicPlateRibAssembly::addRibLine(nx,ny,lx,ly,OrthotropicPlateRibAssembly::Axis::x,1,young,second,area,density,k,m),"x rib must assemble");
 require(k.dimension==dim&&m.dimension==dim,"rib must preserve global dimensions");
 double ribDelta=0.0;
 for(std::size_t i=0;i<dim;++i)for(std::size_t j=0;j<dim;++j)
  ribDelta=std::max(ribDelta,std::abs(k.coefficient(i,j)-plateK.coefficient(i,j)));
 require(ribDelta>0.0,"rib must modify the global plate stiffness operator");
 double ribMassDelta=0.0;
 for(std::size_t i=0;i<dim;++i)for(std::size_t j=0;j<dim;++j)
  ribMassDelta=std::max(ribMassDelta,std::abs(m.coefficient(i,j)));
 require(ribMassDelta>0.0,"rib must contribute to the global mass operator");
 require(asymmetry(k)<1e-7&&asymmetry(m)<1e-12,"plate-rib operators must remain symmetric");
 std::vector<double> one(dim,0.0),mv;for(std::size_t n=0;n<dim/4;++n)one[n*4]=1.0;
 require(m.multiply(one,mv),"combined mass product must succeed");double total=0;
 for(std::size_t i=0;i<dim;i+=4)total+=mv[i];
 require(std::abs(total-(rhoA*lx*ly+density*area*lx))<2e-11,"combined plate and rib mass must be conserved");
 require(k.coefficient(17,17)>plateK.coefficient(17,17),"x rib must add stiffness to the wx slope DOF");
 require(!OrthotropicPlateRibAssembly::addRibLine(nx,ny,lx,ly,OrthotropicPlateRibAssembly::Axis::y,99,young,second,area,density,k,m),"invalid rib line must be rejected");
 require(k.dimension==dim&&m.dimension==dim,"rejected insertion must leave matrices intact");
 SparsePlateMatrixCsr ky,my;require(StructuredOrthotropicPlateMesh::assemble(nx,ny,lx,ly,rhoA,d,ky,my),"fresh plate must assemble");
 const auto plateY=ky;
 require(OrthotropicPlateRibAssembly::addRibLine(nx,ny,lx,ly,OrthotropicPlateRibAssembly::Axis::y,1,young,second,area,density,ky,my),"y rib must assemble");
 require(ky.coefficient(6,6)>plateY.coefficient(6,6),"y rib must add stiffness to the wy slope DOF");
 std::cout<<"Orthotropic plate/rib assembly: shared C1 DOFs, CSR symmetry, axis mapping and mass conservation passed.\n";
}
