#include "SparsePlateConstraints.h"
#include <cmath>
#include <cstdlib>
#include <iostream>
#include <limits>
#include <vector>
using namespace gameand::physics;
namespace {
void require(bool ok,const char* message) {
    if(!ok) { std::cerr << "FAILED: " << message << '\\n'; std::exit(1); }
}
}
int main() {
    SparsePlateMatrixCsr k,m;
    k.dimension=5; m.dimension=5;
    k.rowOffsets={0,2,5,8,11,13};
    k.columnIndices={0,1, 0,1,2, 1,2,3, 2,3,4, 3,4};
    k.values={6.0,-1.0,-1.0,6.0,-1.0,-1.0,6.0,-1.0,-1.0,6.0,-1.0,-1.0,6.0};
    m.rowOffsets=k.rowOffsets; m.columnIndices=k.columnIndices;
    m.values={2.0,0.1,0.1,2.0,0.1,0.1,2.0,0.1,0.1,2.0,0.1,0.1,2.0};
    SparsePlateConstraintReduction reduction;
    SparsePlateMatrixCsr kr,mr;
    require(reduction.apply(k,m,{0,0,4},kr,mr),"valid fixed coordinates must reduce");
    require(kr.dimension==3 && mr.dimension==3,"two fixed coordinates must leave three");
    require(reduction.freeDofIndices==std::vector<std::size_t>({1,2,3}),
        "free-to-original coordinate map must be ordered");
    const double expectedK[9]={6,-1,0,-1,6,-1,0,-1,6};
    const double expectedM[9]={2,0.1,0,0.1,2,0.1,0,0.1,2};
    for(std::size_t i=0;i<3;++i) for(std::size_t j=0;j<3;++j) {
        require(std::abs(kr.coefficient(i,j)-expectedK[i*3+j])<1e-14,
            "reduced stiffness must preserve free-free entries");
        require(std::abs(mr.coefficient(i,j)-expectedM[i*3+j])<1e-14,
            "reduced mass must preserve free-free entries");
    }
    std::vector<double> x={0.5,-0.25,1.25}, y;
    require(kr.multiply(x,y),"reduced CSR matrix must multiply");
    for(std::size_t i=0;i<3;++i) {
        double dense=0.0;
        for(std::size_t j=0;j<3;++j) dense+=expectedK[i*3+j]*x[j];
        require(std::abs(y[i]-dense)<1e-14,"reduced product must match dense result");
    }
    require(!reduction.apply(k,m,{5},kr,mr),"out-of-range constraint must fail");
    require(kr.dimension==0 && mr.dimension==0 && reduction.freeDofIndices.empty(),
        "failed reduction must clear outputs");
    SparsePlateMatrixCsr bad=m; bad.values[0]=std::numeric_limits<double>::quiet_NaN();
    require(!reduction.apply(k,bad,{},kr,mr),"non-finite source matrix must fail");
    std::cout << "Sparse plate constraints: exact symmetric K/M principal reduction, "
        << "coordinate mapping and invalid-input rejection passed.\\n";
}
