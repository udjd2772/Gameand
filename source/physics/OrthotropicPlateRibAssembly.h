#pragma once
#include "OrthotropicPlateMesh.h"
#include "OrthotropicPlateRibElement.h"
#include <algorithm>
#include <cmath>
#include <cstddef>
#include <limits>
#include <utility>
#include <vector>
namespace gameand::physics {
// Conforming rib lines share the plate's C1 Hermite nodes. X ribs use [w,wx];
// Y ribs use [w,wy]. A call atomically adds one complete line to global K and M.
struct OrthotropicPlateRibAssembly {
 enum class Axis { x, y };
 static bool addRibLine(std::size_t ex,std::size_t ey,double lx,double ly,Axis axis,
   std::size_t line,double young,double secondMoment,double area,double density,
   SparsePlateMatrixCsr& stiffness,SparsePlateMatrixCsr& mass) {
  constexpr auto max=std::numeric_limits<std::size_t>::max();
  if(ex==0||ey==0||ex==max||ey==max||ex>max/ey)return false;
  const auto nx=ex+1,ny=ey+1;
  if(nx>max/ny||nx*ny>max/4)return false;
  const auto dim=nx*ny*4;
  if((axis!=Axis::x&&axis!=Axis::y)||!validPair(stiffness,mass,dim)||!std::isfinite(lx)||!std::isfinite(ly)
     ||lx<=0||ly<=0)return false;
  const bool horizontal=axis==Axis::x;
  const auto segments=horizontal?ex:ey;
  if(line>=(horizontal?ny:nx))return false;
  const auto span=(horizontal?lx:ly)/static_cast<double>(segments);
  OrthotropicPlateRibElement::Matrix lk{},lm{};
  if(!OrthotropicPlateRibElement::calculate(span,young,secondMoment,area,density,lk,lm))return false;
  using T=SparsePlateMatrixCsr::Triplet;
  std::vector<T> ke,me;
  ke.reserve(stiffness.nonzeroCount()+segments*16);
  me.reserve(mass.nonzeroCount()+segments*16);
  append(stiffness,ke);append(mass,me);
  for(std::size_t s=0;s<segments;++s) {
   const auto n0=horizontal?s+nx*line:line+nx*s;
   const auto n1=horizontal?n0+1:n0+nx;
   const auto slope=horizontal?1u:2u;
   const std::size_t dofs[4]{n0*4,n0*4+slope,n1*4,n1*4+slope};
   for(std::size_t i=0;i<4;++i)for(std::size_t j=0;j<4;++j) {
    const auto kv=lk[i*4+j],mv=lm[i*4+j];
    if(kv!=0)ke.push_back({dofs[i],dofs[j],kv});
    if(mv!=0)me.push_back({dofs[i],dofs[j],mv});
   }
  }
  SparsePlateMatrixCsr nk,nm;
  if(!makeCsr(dim,ke,nk)||!makeCsr(dim,me,nm))return false;
  stiffness=std::move(nk);mass=std::move(nm);return true;
 }
private:
 static bool validPair(const SparsePlateMatrixCsr& k,const SparsePlateMatrixCsr& m,std::size_t dim) {
  const auto valid=[dim](const SparsePlateMatrixCsr& a) {
   if(a.dimension!=dim||a.rowOffsets.size()!=dim+1||a.columnIndices.size()!=a.values.size()
      ||a.rowOffsets.front()!=0||a.rowOffsets.back()!=a.values.size())return false;
   for(std::size_t r=0;r<dim;++r) {
    if(a.rowOffsets[r]>a.rowOffsets[r+1]||a.rowOffsets[r+1]>a.values.size())return false;
    std::size_t prev=0;bool first=true;
    for(auto p=a.rowOffsets[r];p<a.rowOffsets[r+1];++p) {
     const auto c=a.columnIndices[p];
     if(c>=dim||!std::isfinite(a.values[p])||(!first&&c<=prev))return false;
     prev=c;first=false;
    }
   }return true;
  };return valid(k)&&valid(m);
 }
 static void append(const SparsePlateMatrixCsr& a,std::vector<SparsePlateMatrixCsr::Triplet>& e) {
  for(std::size_t r=0;r<a.dimension;++r)
   for(auto p=a.rowOffsets[r];p<a.rowOffsets[r+1];++p)e.push_back({r,a.columnIndices[p],a.values[p]});
 }
 static bool makeCsr(std::size_t dim,std::vector<SparsePlateMatrixCsr::Triplet>& e,SparsePlateMatrixCsr& out) {
  using T=SparsePlateMatrixCsr::Triplet;
  std::sort(e.begin(),e.end(),[](const T& a,const T& b){return a.row<b.row||(a.row==b.row&&a.column<b.column);});
  out={};out.dimension=dim;out.rowOffsets.assign(dim+1,0);
  for(std::size_t i=0;i<e.size();) {
   const auto r=e[i].row,c=e[i].column;double v=0;
   do{v+=e[i++].value;}while(i<e.size()&&e[i].row==r&&e[i].column==c);
   if(r>=dim||c>=dim||!std::isfinite(v)){out={};return false;}
   if(v!=0){out.columnIndices.push_back(c);out.values.push_back(v);++out.rowOffsets[r+1];}
  }
  for(std::size_t r=0;r<dim;++r)out.rowOffsets[r+1]+=out.rowOffsets[r];
  return true;
 }
};
} // namespace gameand::physics
