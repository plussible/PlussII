#pragma once
#include "CodeM/core/Complex.h"
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <limits>

namespace pluss::codem::native::cpu {
// Complex extrema return an input value. Compare magnitude first and
// principal phase in (-pi,pi] second. Signed zeros tie. Propagate the first
// NaN even if its other component is infinite.
template<class C>
static double phase_key(C z) {
  return std::atan2(z.imag()==0 ? 0.0 : double(z.imag()),
                    z.real()==0 ? 0.0 : double(z.real()));
}

template<class C>
static int compare_radius(C x,C y,double a,double b) {
  if (a!=b) return a>b ? 1 : -1;
  if (a>=std::numeric_limits<double>::min() && std::isfinite(a)) return 0;
  // Squaring can underflow or overflow even when the components are finite.
  // Scale both candidates by the same power of two before comparing.
  const double u=std::max(std::abs(double(x.real())),std::abs(double(x.imag())));
  const double v=std::max(std::abs(double(y.real())),std::abs(double(y.imag())));
  const double scale=std::max(u,v);
  if (scale==0 || !std::isfinite(scale)) return (u>v)-(u<v);
  const int shift=-std::ilogb(scale);
  auto norm=[&](C z) {
    const double r=std::scalbn(double(z.real()),shift);
    const double i=std::scalbn(double(z.imag()),shift);
    return r*r+i*i;
  };
  a=norm(x);
  b=norm(y);
  return (a>b)-(a<b);
}

template<class C>
static double radius_squared(C z) {
  const double r=z.real(), i=z.imag();
  return r*r+i*i;
}

template<class C>
static int complex_order(C x,C y,double a,double b) {
  int order=compare_radius(x,y,a,b);
  if (order!=0 || x==y) return order;
  const auto left=phase_key(x),right=phase_key(y);
  return (left>right)-(left<right);
}

template<class C,bool IsMax>
static C complex_pick(C x,C y) {
  const double a=radius_squared(x), b=radius_squared(y);
  if (std::isnan(a)) return x;
  if (std::isnan(b)) return y;
  const int order=complex_order(x,y,a,b);
  return (IsMax ? order<0 : order>0) ? y : x;
}

template<class C,bool IsMax>
static C complex_extremum(const C* x,std::int64_t n,std::int64_t stride,std::int64_t* index=nullptr) {
  if (index) *index=0;
  C best=x[0];
  double radius=0;
  constexpr int tile=128;
  double keys[tile];
  for (std::int64_t base=0;base<n;base+=tile) {
    const int count=int(std::min<std::int64_t>(tile,n-base));
    for (int j=0;j<count;++j) {
      const C z=x[(base+j)*stride];
      const double r=z.real(),i=z.imag();
      keys[j]=r*r+i*i;
    }
    for (int j=0;j<count;++j) {
      const C z=x[(base+j)*stride];
      if (std::isnan(keys[j])) {
        if (index) *index=base+j;
        return z;
      }
      if (base+j==0) { radius=keys[j]; continue; }
      const int order=complex_order(z,best,keys[j],radius);
      if (IsMax ? order>0 : order<0) {
        best=z;
        radius=keys[j];
        if (index) *index=base+j;
      }
    }
  }
  return best;
}

} // namespace pluss::codem::native::cpu
