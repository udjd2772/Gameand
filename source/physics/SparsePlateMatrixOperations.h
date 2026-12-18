#pragma once
#include "OrthotropicPlateMesh.h"
#include <cmath>
#include <cstddef>
#include <vector>
namespace gameand::physics {
// Offline CSR algebra. Deterministic sorted merge; inputs are never modified.
struct SparsePlateMatrixOperations {
 static bool valid(const SparsePlateMatrixCsr& a) {
  if(a.rowOffsets.size()!=a.dimension+1||a.columnIndices.size()!=a.values.size()
     ||a.rowOffsets.empty()||a.rowOffsets.front()!=0||a.rowOffsets.back()!=a.values.size())return false;
  for(std::size_t r=0;r<a.dimension;++r){
   if(a.rowOffsets[r]>a.rowOffsets[r+1]||a.rowOffsets[r+1]>a.values.size())return false;
   std::size_t previous=0;bool first=true;
   for(std::size_t p=a.rowOffsets[r];p<a.rowOffsets[r+1];++p){
    const auto c=a.columnIndices[p];
    if(c>=a.dimension||!std::isfinite(a.values[p])||(!first&&c<=previous))return false;
    previous=c;first=false;
   }
  }
  return true;
 }
 static bool add(const SparsePlateMatrixCsr& a,const SparsePlateMatrixCsr& b,SparsePlateMatrixCsr& result) {
  result={};if(!valid(a)||!valid(b)||a.dimension!=b.dimension)return false;
  result.dimension=a.dimension;result.rowOffsets.assign(a.dimension+1,0);
  for(std::size_t r=0;r<a.dimension;++r){
   auto i=a.rowOffsets[r],ie=a.rowOffsets[r+1],j=b.rowOffsets[r],je=b.rowOffsets[r+1];
   while(i<ie||j<je){
    std::size_t col=0;double value=0;
    if(j==je||(i<ie&&a.columnIndices[i]<b.columnIndices[j])){col=a.columnIndices[i];value=a.values[i++];}
    else if(i==ie||b.columnIndices[j]<a.columnIndices[i]){col=b.columnIndices[j];value=b.values[j++];}
    else{col=a.columnIndices[i];value=a.values[i++]+b.values[j++];}
    if(!std::isfinite(value)){result={};return false;}
    if(value!=0){result.columnIndices.push_back(col);result.values.push_back(value);}
   }
   result.rowOffsets[r+1]=result.values.size();
  }
  return true;
 }
};
} // namespace gameand::physics
