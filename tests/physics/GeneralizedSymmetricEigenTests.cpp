#include "GeneralizedSymmetricEigen.h"
#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <iostream>
#include <limits>
#include <vector>
using gameand::physics::GeneralizedSymmetricEigenResult;
using gameand::physics::solveGeneralizedSymmetricEigen;
namespace
{
void require(bool ok,const char* message)
{
    if(!ok){std::cerr<<"FAILED: "<<message<<'\\n';std::exit(1);}
}
}
int main()
{
    const std::vector<double> k{6.0,-2.0,-2.0,4.0};
    const std::vector<double> m{2.0,0.25,0.25,1.0};
    GeneralizedSymmetricEigenResult r;
    require(solveGeneralizedSymmetricEigen(k,m,2,r),"coupled SPD problem solves");
    require(r.eigenvalues.size()==2 && r.eigenvectors.size()==4,
            "all eigenpairs returned");
    require(r.eigenvalues[0]>0.0 && r.eigenvalues[0]<r.eigenvalues[1],
            "positive eigenvalues sorted ascending");
    for(std::size_t mode=0;mode<2;++mode)
    {
        const double x0=r.eigenvectors[mode], x1=r.eigenvectors[2+mode];
        const double k0=k[0]*x0+k[1]*x1, k1=k[2]*x0+k[3]*x1;
        const double m0=m[0]*x0+m[1]*x1, m1=m[2]*x0+m[3]*x1;
        const double lambda=r.eigenvalues[mode];
        const double residual=std::hypot(k0-lambda*m0,k1-lambda*m1);
        const double scale=std::hypot(k0,k1)+std::abs(lambda)*std::hypot(m0,m1);
        require(residual<=2.0e-12*std::max(1.0,scale),
                "eigenpair residual Kx-lambdaMx closes");
    }
    for(std::size_t a=0;a<2;++a)
        for(std::size_t b=0;b<2;++b)
        {
            const double a0=r.eigenvectors[a],a1=r.eigenvectors[2+a];
            const double b0=r.eigenvectors[b],b1=r.eigenvectors[2+b];
            const double dot=a0*(m[0]*b0+m[1]*b1)
                +a1*(m[2]*b0+m[3]*b1);
            require(std::abs(dot-(a==b?1.0:0.0))<2.0e-12,
                    "modes are mass-orthonormal");
        }
    const std::vector<double> dk{9.0,0.0,0.0,64.0};
    const std::vector<double> dm{1.0,0.0,0.0,4.0};
    require(solveGeneralizedSymmetricEigen(dk,dm,2,r),"diagonal problem solves");
    require(std::abs(r.eigenvalues[0]-9.0)<1.0e-12
        && std::abs(r.eigenvalues[1]-16.0)<1.0e-12,
        "diagonal eigenvalues match stiffness/mass ratios");
    const std::vector<double> badM{1.0,0.0,0.0,-1.0};
    require(!solveGeneralizedSymmetricEigen(k,badM,2,r),"indefinite M rejected");
    const std::vector<double> badK{1.0,0.2,0.0,2.0};
    require(!solveGeneralizedSymmetricEigen(badK,m,2,r),"asymmetric K rejected");
    const std::vector<double> infK{1.0,0.0,0.0,
        std::numeric_limits<double>::infinity()};
    require(!solveGeneralizedSymmetricEigen(infK,m,2,r),"non-finite K rejected");
    require(!solveGeneralizedSymmetricEigen(k,m,0,r),"empty problem rejected");
    std::cout<<"Generalized symmetric eigen solver diagnostic: FP64 residual, "
        <<"mass orthogonality, analytic and invalid-input cases passed.\\n";
    return 0;
}
