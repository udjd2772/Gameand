#include "OrthotropicPlateEdgeFoundation.h"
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
 SparsePlateMatrixCsr k;require(OrthotropicPlateEdgeFoundation::assemble(nx,ny,lx,ly,kw,kr,k),"valid support assembly");
 require(k.dimension==dim&&k.nonzeroCount()>0,"global support coordinates");require(asym(k)<1e-12,"symmetric edge stiffness");
 std::vector<double>q(dim,0);for(std::size_t n=0;n<dim/4;++n)q[n*4]=1;
 const auto expected=kw*2*(lx+ly);require(std::abs(energy(k,q)-expected)<2e-12*expected,"uniform displacement perimeter energy");
 std::fill(q.begin(),q.end(),0);for(std::size_t y=0;y<=ny;++y)for(std::size_t x=0;x<=nx;++x){const auto d=(x+npx*y)*4;const auto px=lx*static_cast<double>(x)/nx;q[d]=px;q[d+1]=1;}
 const auto expectedTilt=kw*(2*lx*lx*lx/3+ly*lx*lx)+kr*2*ly;
 require(std::abs(energy(k,q)-expectedTilt)<3e-12*std::max(1.0,expectedTilt),"affine tilt exact edge energy");
 SparsePlateMatrixCsr zero;require(OrthotropicPlateEdgeFoundation::assemble(nx,ny,lx,ly,0,0,zero)&&zero.dimension==dim&&zero.nonzeroCount()==0,"zero foundation");
 require(!OrthotropicPlateEdgeFoundation::assemble(nx,ny,lx,ly,-1,kr,zero)&&zero.dimension==0,"negative coefficient rejected");
 require(!OrthotropicPlateEdgeFoundation::assemble(nx,ny,lx,ly,kw,std::numeric_limits<double>::infinity(),zero),"infinite coefficient rejected");
 std::cout<<"Orthotropic plate edge foundation: symmetric CSR integration, perimeter energy, affine tilt and invalid-input checks passed.\n";
}
