#pragma once
#include "OrthotropicPlateMesh.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <limits>
#include <vector>
namespace gameand::physics {
struct OrthotropicPlateEdgeFoundation {
 static bool assemble(std::size_t nx,std::size_t ny,double lx,double ly,double kw,double kr,SparsePlateMatrixCsr& out) {
  out={};constexpr auto mx=std::numeric_limits<std::size_t>::max();
  if(!nx||!ny||nx==mx||ny==mx||!std::isfinite(lx)||!std::isfinite(ly)||!std::isfinite(kw)||!std::isfinite(kr)||lx<=0||ly<=0||kw<0||kr<0)return false;
  const auto npx=nx+1,npy=ny+1;if(npx>mx/npy)return false;const auto nodes=npx*npy;
  if(nodes>mx/4||nx>mx/ny||nx*ny>mx/64)return false;
  const auto dim=nodes*4;const auto dx=lx/static_cast<double>(nx);const auto dy=ly/static_cast<double>(ny);
  if(!std::isfinite(dx)||!std::isfinite(dy)||dx<=0||dy<=0)return false;
  std::vector<SparsePlateMatrixCsr::Triplet> e;e.reserve((2*nx+2*ny)*64);
  for(std::size_t x=0;x<nx;++x){add(e,dx,{x,(x+1)},true,kw,kr);add(e,dx,{x+npx*ny,(x+1)+npx*ny},true,kw,kr);}
  for(std::size_t y=0;y<ny;++y){add(e,dy,{npx*y,npx*(y+1)},false,kw,kr);add(e,dy,{nx+npx*y,nx+npx*(y+1)},false,kw,kr);}
  return makeCsr(dim,e,out);
 }
private:
 static void add(std::vector<SparsePlateMatrixCsr::Triplet>&e,double L,std::array<std::size_t,2> nodes,bool horizontal,double kw,double kr){
  constexpr std::array<double,4> p{{.06943184420297371,.33000947820757187,.6699905217924281,.9305681557970262}};
  constexpr std::array<double,4> w{{.1739274225687269,.3260725774312731,.3260725774312731,.1739274225687269}};
  const auto a=nodes[0]*4,b=nodes[1]*4;
  const std::array<std::size_t,8>dof=horizontal?std::array<std::size_t,8>{{a,a+1,b,b+1,a+2,a+3,b+2,b+3}}:std::array<std::size_t,8>{{a,a+2,b,b+2,a+1,a+3,b+1,b+3}};
  for(std::size_t g=0;g<4;++g){const auto t=p[g],t2=t*t,t3=t2*t;const std::array<double,4>h{{1-3*t2+2*t3,L*(t-2*t2+t3),3*t2-2*t3,L*(-t2+t3)}};const auto s=w[g]*L;
   for(std::size_t i=0;i<4;++i)for(std::size_t j=0;j<4;++j){const auto v=s*h[i]*h[j];if(kw!=0)e.push_back({dof[i],dof[j],kw*v});if(kr!=0)e.push_back({dof[i+4],dof[j+4],kr*v});}
  }
 }
 static bool makeCsr(std::size_t dim,std::vector<SparsePlateMatrixCsr::Triplet>&e,SparsePlateMatrixCsr&out){
  using T=SparsePlateMatrixCsr::Triplet;std::sort(e.begin(),e.end(),[](const T&a,const T&b){return a.row<b.row||(a.row==b.row&&a.column<b.column);});
  out={};out.dimension=dim;out.rowOffsets.assign(dim+1,0);
  for(std::size_t i=0;i<e.size();){const auto r=e[i].row,c=e[i].column;double sum=0;do{sum+=e[i].value;++i;}while(i<e.size()&&e[i].row==r&&e[i].column==c);
   if(r>=dim||c>=dim||!std::isfinite(sum)){out={};return false;}if(sum!=0){out.columnIndices.push_back(c);out.values.push_back(sum);++out.rowOffsets[r+1];}}
  for(std::size_t r=0;r<dim;++r)out.rowOffsets[r+1]+=out.rowOffsets[r];return true;
 }
};
} // namespace gameand::physics
