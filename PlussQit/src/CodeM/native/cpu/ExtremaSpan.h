#pragma once
#include "CpuDispatch.h"
#include <algorithm>
#include <cmath>
#include <cstring>
#include <limits>
#include <type_traits>
#if defined(__x86_64__) && (defined(__GNUC__) || defined(__clang__))
#include <immintrin.h>
#elif defined(__aarch64__)
#include <arm_neon.h>
#endif

namespace pluss::codem::native::cpu::extrema {

// SIMD min/max can choose either sign of zero. Preserve the first input
// zero when it wins. Do not rescan the common nonzero case.
template<bool Max,class T>
inline T finish(const T* p,std::int64_t i,std::int64_t n,T best) {
  for (;i<n;++i) {
    if (std::isnan(p[i])) return p[i];
    best=Max ? std::max(best,p[i]) : std::min(best,p[i]);
  }
  if (best==0)
    for (std::int64_t j=0;j<n;++j) if (p[j]==0) return p[j];
  return best;
}

#if defined(__x86_64__) && (defined(__GNUC__) || defined(__clang__))
// x86 min/max can discard a NaN on a later comparison. Keep a second
// vector of unordered flags and inspect it once at the end of the span.
template<bool Max,class T>
__attribute__((target("avx2")))
T avx2(const T* p,std::int64_t n) {
  constexpr int lanes=32/sizeof(T);
  typedef T Vec __attribute__((vector_size(32)));
  Vec best[4],bad[4]{};
  std::memcpy(best,p,sizeof(best));
  for (int j=0;j<4;++j) {
    if constexpr (sizeof(T)==4) bad[j]=_mm256_cmp_ps(best[j],best[j],_CMP_UNORD_Q);
    else bad[j]=_mm256_cmp_pd(best[j],best[j],_CMP_UNORD_Q);
  }
  std::int64_t i=4*lanes;
  for (;i+4*lanes<=n;i+=4*lanes) {
    for (int j=0;j<4;++j) {
      if constexpr (sizeof(T)==4) {
        const auto v=_mm256_loadu_ps(p+i+j*lanes);
        bad[j]=_mm256_or_ps(bad[j],_mm256_cmp_ps(v,v,_CMP_UNORD_Q));
        best[j]=Max ? _mm256_max_ps(best[j],v) : _mm256_min_ps(best[j],v);
      } else {
        const auto v=_mm256_loadu_pd(p+i+j*lanes);
        bad[j]=_mm256_or_pd(bad[j],_mm256_cmp_pd(v,v,_CMP_UNORD_Q));
        best[j]=Max ? _mm256_max_pd(best[j],v) : _mm256_min_pd(best[j],v);
      }
    }
  }
  for (int j=1;j<4;++j) {
    if constexpr (sizeof(T)==4) {
      bad[0]=_mm256_or_ps(bad[0],bad[j]);
      best[0]=Max ? _mm256_max_ps(best[0],best[j]) : _mm256_min_ps(best[0],best[j]);
    } else {
      bad[0]=_mm256_or_pd(bad[0],bad[j]);
      best[0]=Max ? _mm256_max_pd(best[0],best[j]) : _mm256_min_pd(best[0],best[j]);
    }
  }
  if constexpr (sizeof(T)==4) {
    if (_mm256_movemask_ps(bad[0])) return std::numeric_limits<T>::quiet_NaN();
  } else if (_mm256_movemask_pd(bad[0])) return std::numeric_limits<T>::quiet_NaN();
  T value=best[0][0];
  for (int j=1;j<lanes;++j) value=Max ? std::max(value,T(best[0][j])) : std::min(value,T(best[0][j]));
  return finish<Max>(p,i,n,value);
}
#elif defined(__aarch64__)
template<bool Max,class T>
T neon(const T* p,std::int64_t n) {
  // FMAX/FMIN propagate NaNs, unlike FMAXNM/FMINNM.
  auto load=[](const T* x) {
    if constexpr (sizeof(T)==4) return vld1q_f32(x);
    else return vld1q_f64(x);
  };
  auto merge=[](auto x,auto y) {
    if constexpr (sizeof(T)==4) return Max ? vmaxq_f32(x,y) : vminq_f32(x,y);
    else return Max ? vmaxq_f64(x,y) : vminq_f64(x,y);
  };
  constexpr int lanes=16/sizeof(T);
  decltype(load(p)) best[4];
  for (int j=0;j<4;++j) best[j]=load(p+j*lanes);
  std::int64_t i=4*lanes;
  for (;i+4*lanes<=n;i+=4*lanes)
    for (int j=0;j<4;++j) best[j]=merge(best[j],load(p+i+j*lanes));
  auto v=merge(merge(best[0],best[1]),merge(best[2],best[3]));
  T value;
  if constexpr (sizeof(T)==4) value=Max ? vmaxvq_f32(v) : vminvq_f32(v);
  else value=Max ? vmaxvq_f64(v) : vminvq_f64(v);
  return finish<Max>(p,i,n,value);
}
#endif
template<bool Max,class T>
inline bool reduce(const T* p,std::int64_t n,T& value) {
  if (n<64) return false;
  const auto route=dispatch::arithmetic().selected.route;
#if defined(__x86_64__) && (defined(__GNUC__) || defined(__clang__))
  if (route==dispatch::Route::Avx2 || route==dispatch::Route::Avx512) {
    value=avx2<Max>(p,n);
    return true;
  }
#elif defined(__aarch64__)
  if (route==dispatch::Route::Neon || route==dispatch::Route::Accelerate) {
    value=neon<Max>(p,n);
    return true;
  }
#endif
  return false;
}
} // namespace pluss::codem::native::cpu::extrema
