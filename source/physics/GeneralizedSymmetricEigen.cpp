#include "GeneralizedSymmetricEigen.h"
#include <algorithm>
#include <cmath>
#include <limits>
#include <numeric>
namespace gameand::physics
{
namespace
{
bool finiteMatrix(const std::vector<double>& a) noexcept
{
    return std::all_of(a.begin(), a.end(),
        [](double x) { return std::isfinite(x); });
}
bool symmetric(const std::vector<double>& a, std::size_t n) noexcept
{
    double scale = 0.0;
    for (double x : a) scale = std::max(scale, std::abs(x));
    const double limit = 1.0e-12 * std::max(1.0, scale);
    for (std::size_t i = 0; i < n; ++i)
        for (std::size_t j = i + 1; j < n; ++j)
            if (std::abs(a[i*n+j] - a[j*n+i]) > limit) return false;
    return true;
}
bool cholesky(const std::vector<double>& a, std::size_t n,
              std::vector<double>& l)
{
    l.assign(n*n, 0.0);
    double scale = 0.0;
    for (std::size_t i = 0; i < n; ++i)
        scale = std::max(scale, std::abs(a[i*n+i]));
    const double minimumPivot = 64.0 * std::numeric_limits<double>::epsilon() * scale;
    for (std::size_t i = 0; i < n; ++i)
        for (std::size_t j = 0; j <= i; ++j)
        {
            double value = 0.5 * (a[i*n+j] + a[j*n+i]);
            for (std::size_t k = 0; k < j; ++k)
                value -= l[i*n+k] * l[j*n+k];
            if (i == j)
            {
                if (!std::isfinite(value) || value <= minimumPivot) return false;
                l[i*n+j] = std::sqrt(value);
            }
            else l[i*n+j] = value / l[j*n+j];
        }
    return true;
}
bool jacobi(std::vector<double>& a, std::size_t n, std::vector<double>& v,
            double tolerance, std::size_t maximumSweeps)
{
    v.assign(n*n, 0.0);
    for (std::size_t i = 0; i < n; ++i) v[i*n+i] = 1.0;
    for (std::size_t sweep = 0; sweep < maximumSweeps; ++sweep)
    {
        double largest = 0.0, diagonal = 0.0;
        for (std::size_t p = 0; p < n; ++p)
        {
            diagonal = std::max(diagonal, std::abs(a[p*n+p]));
            for (std::size_t q = p+1; q < n; ++q)
                largest = std::max(largest, std::abs(a[p*n+q]));
        }
        if (largest <= tolerance * std::max(1.0, diagonal)) return true;
        for (std::size_t p = 0; p < n; ++p)
            for (std::size_t q = p+1; q < n; ++q)
            {
                const double apq = a[p*n+q], app = a[p*n+p], aqq = a[q*n+q];
                if (std::abs(apq) <= tolerance
                    * std::max(1.0, std::max(std::abs(app), std::abs(aqq)))) continue;
                const double tau = (aqq-app)/(2.0*apq);
                const double t = std::copysign(1.0, tau)
                    /(std::abs(tau)+std::hypot(1.0,tau));
                const double c = 1.0/std::sqrt(1.0+t*t), s = t*c;
                a[p*n+p] = app-t*apq; a[q*n+q] = aqq+t*apq;
                a[p*n+q] = 0.0; a[q*n+p] = 0.0;
                for (std::size_t k = 0; k < n; ++k)
                {
                    if (k != p && k != q)
                    {
                        const double kp = a[k*n+p], kq = a[k*n+q];
                        a[k*n+p] = c*kp-s*kq; a[p*n+k] = a[k*n+p];
                        a[k*n+q] = s*kp+c*kq; a[q*n+k] = a[k*n+q];
                    }
                    const double vp = v[k*n+p], vq = v[k*n+q];
                    v[k*n+p] = c*vp-s*vq; v[k*n+q] = s*vp+c*vq;
                }
            }
    }
    return false;
}
}
bool solveGeneralizedSymmetricEigen(const std::vector<double>& stiffness,
    const std::vector<double>& mass, std::size_t n,
    GeneralizedSymmetricEigenResult& result, double tolerance,
    std::size_t maximumSweeps)
{
    result = {};
    if (n == 0 || n > 512 || n > std::numeric_limits<std::size_t>::max()/n
        || stiffness.size() != n*n || mass.size() != n*n
        || !finiteMatrix(stiffness) || !finiteMatrix(mass)
        || !std::isfinite(tolerance) || tolerance <= 0.0 || tolerance >= 1.0
        || maximumSweeps == 0 || !symmetric(stiffness,n) || !symmetric(mass,n))
        return false;
    std::vector<double> l;
    if (!cholesky(mass,n,l)) return false;

    // Solve L*invL=I, then whiten K to C=invL*K*invL^T.
    std::vector<double> invL(n*n,0.0);
    for (std::size_t col=0; col<n; ++col)
        for (std::size_t row=0; row<n; ++row)
        {
            double x = row==col ? 1.0 : 0.0;
            for (std::size_t k=0; k<row; ++k) x -= l[row*n+k]*invL[k*n+col];
            invL[row*n+col] = x/l[row*n+row];
        }
    std::vector<double> left(n*n,0.0), c(n*n,0.0);
    for (std::size_t i=0;i<n;++i)
        for (std::size_t j=0;j<n;++j)
            for (std::size_t k=0;k<n;++k)
                left[i*n+j] += invL[i*n+k]*stiffness[k*n+j];
    for (std::size_t i=0;i<n;++i)
        for (std::size_t j=0;j<n;++j)
            for (std::size_t k=0;k<n;++k)
                c[i*n+j] += left[i*n+k]*invL[j*n+k];
    for (std::size_t i=0;i<n;++i)
        for (std::size_t j=i+1;j<n;++j)
        {
            const double x=0.5*(c[i*n+j]+c[j*n+i]);
            c[i*n+j]=x; c[j*n+i]=x;
        }
    std::vector<double> y;
    if (!jacobi(c,n,y,tolerance,maximumSweeps)) return false;

    std::vector<std::size_t> order(n);
    std::iota(order.begin(),order.end(),std::size_t{0});
    std::sort(order.begin(),order.end(),[&](std::size_t a,std::size_t b)
        { return c[a*n+a] < c[b*n+b]; });
    result.eigenvalues.resize(n);
    result.eigenvectors.assign(n*n,0.0);
    for (std::size_t mode=0; mode<n; ++mode)
    {
        const auto source=order[mode];
        result.eigenvalues[mode]=c[source*n+source];
        // Back-substitute L^T*x=y, retaining column-wise eigenvectors.
        for (std::size_t reverse=0; reverse<n; ++reverse)
        {
            const auto row=n-1-reverse;
            double x=y[row*n+source];
            for (std::size_t k=row+1;k<n;++k)
                x-=l[k*n+row]*result.eigenvectors[k*n+mode];
            result.eigenvectors[row*n+mode]=x/l[row*n+row];
        }
    }
    return finiteMatrix(result.eigenvalues) && finiteMatrix(result.eigenvectors);
}
}
