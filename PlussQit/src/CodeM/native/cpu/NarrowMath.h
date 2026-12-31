#pragma once
#include "VectorMath.h"
#include "CodeM/core/Half.h"
#include "CodeM/core/SeriesSlim.h"
#include "MSharp/Parallel.h"
#include <algorithm>
#include <cstring>

namespace pluss::codem::native::cpu::narrow {

// Convert complete tiles without an intermediate Series. Keep the platform
// conversions behind the same runtime capability check as typed arithmetic.
template<class T>
struct Codec {
  void (*decode)(const T*, float*, int);
  void (*encode)(const float*, T*, int);
};

#if defined(__x86_64__) && (defined(__GNUC__) || defined(__clang__))
__attribute__((target("avx2,f16c")))
inline void expand(const Float16* x, float* y, int n) {
  int i=0;
  for (;i+8<=n;i+=8) {
    __m128i bits;
    std::memcpy(&bits,x+i,sizeof(bits));
    _mm256_storeu_ps(y+i,_mm256_cvtph_ps(bits));
  }
  for (;i<n;++i) y[i]=float16_to_float(x[i]);
}

__attribute__((target("avx2,f16c")))
inline void pack(const float* x, Float16* y, int n) {
  int i=0;
  for (;i+8<=n;i+=8) {
    const auto bits=_mm256_cvtps_ph(_mm256_loadu_ps(x+i),_MM_FROUND_TO_NEAREST_INT);
    std::memcpy(y+i,&bits,sizeof(bits));
  }
  for (;i<n;++i) y[i]=float16_from_float(x[i]);
}
#elif defined(__aarch64__) && defined(__ARM_NEON)
inline void expand(const Float16* x, float* y, int n) {
  int i=0;
  for (;i+4<=n;i+=4) {
    float16x4_t bits;
    std::memcpy(&bits,x+i,sizeof(bits));
    vst1q_f32(y+i,vcvt_f32_f16(bits));
  }
  for (;i<n;++i) y[i]=float16_to_float(x[i]);
}

inline void pack(const float* x, Float16* y, int n) {
  int i=0;
  for (;i+4<=n;i+=4) {
    const auto bits=vcvt_f16_f32(vld1q_f32(x+i));
    std::memcpy(y+i,&bits,sizeof(bits));
  }
  for (;i<n;++i) y[i]=float16_from_float(x[i]);
}
#endif

template<class T>
inline Codec<T> codec() {
  if constexpr (std::is_same_v<T,BFloat16>) {
    // Integer shifts and ties-to-even rounding, including quiet NaNs.
    return {[](const T* x,float* y,int n) {
              for (int i=0;i<n;++i) y[i]=bfloat16_to_float(x[i]);
            },[](const float* x,T* y,int n) {
              for (int i=0;i<n;++i) y[i]=bfloat16_from_float(x[i]);
            }};
  } else {
    static_assert(std::is_same_v<T,Float16>);
    const auto route=dispatch::arithmetic().selected.route;
#if defined(__x86_64__) && (defined(__GNUC__) || defined(__clang__))
    if ((route==dispatch::Route::Avx2 || route==dispatch::Route::Avx512) &&
        dispatch::capabilities().f16c) return {expand,pack};
#elif defined(__aarch64__) && defined(__ARM_NEON)
    if (route==dispatch::Route::Neon || route==dispatch::Route::Accelerate) return {expand,pack};
#endif
    return {[](const T* x,float* y,int n) {
              for (int i=0;i<n;++i) y[i]=float16_to_float(x[i]);
            },[](const float* x,T* y,int n) {
              for (int i=0;i<n;++i) y[i]=float16_from_float(x[i]);
            }};
  }
}

template<class T, class Fn>
bool transform(const Series& a, Series& out, Fn fn) {
  if (a.numel()<8 || !a.is_contiguous() || !out.is_contiguous() ||
      a.numel()!=out.numel() || a.scalar_type()!=out.scalar_type() ||
      std::fegetround()!=FE_TONEAREST ||
      dispatch::arithmetic().selected.route==dispatch::Route::Baseline) return false;
  const auto* x=reinterpret_cast<const T*>(a.raw_data());
  auto* y=reinterpret_cast<T*>(out.raw_data());
  const auto convert=codec<T>();
  pluss::msharp::parallel_for(0,a.numel(),16384,[&](std::int64_t first,std::int64_t last) {
    constexpr int tile=512;
    alignas(64) float in[tile], result[tile];
    for (auto base=first;base<last;base+=tile) {
      const int n=int(std::min<std::int64_t>(tile,last-base));
      convert.decode(x+base,in,n);
      fn(in,result,n);
      convert.encode(result,y+base,n);
    }
  });
  return true;
}

template<class T, math_span::Op op>
bool unary(const Series& a,Series& out) {
  return transform<T>(a,out,[](const float* x,float* y,int n) {
    math_span::apply<op>(x,y,n);
  });
}
} // namespace pluss::codem::native::cpu::narrow
