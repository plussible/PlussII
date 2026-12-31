#pragma once
#include "CodeM/native/cpu/CpuDispatch.h"
#include "CodeM/native/cpu/Simd.h"
#include <bit>
#include <cfenv>
#include <cmath>
#include <limits>
#if defined(__x86_64__) && (defined(__clang__) || defined(__GNUC__))
#include <immintrin.h>
#elif defined(__aarch64__)
#include <arm_neon.h>
#endif

namespace pluss::codem::native::cpu::math_span {
enum class Op { exp, log, sin, cos, tanh, sqrt };

template<Op op, class T>
inline T scalar(T x) {
  // Some float libm implementations lose two ULP even in scalar tails.
  if constexpr (std::is_same_v<T,float> && op!=Op::sqrt)
    return static_cast<float>(scalar<op>(static_cast<double>(x)));
  if constexpr (op == Op::exp) return std::exp(x);
  if constexpr (op == Op::log) return std::log(x);
  if constexpr (op == Op::sin) return std::sin(x);
  if constexpr (op == Op::cos) return std::cos(x);
  if constexpr (op == Op::tanh) return std::tanh(x);
  return std::sqrt(x);
}

#if (defined(__GNUC__) || defined(__clang__)) && (defined(__x86_64__) || defined(__aarch64__))
#define PLUSS_MATH_INLINE inline __attribute__((always_inline))

// Evaluate in binary64 even for float input. Keep the split constants separate
// so subtraction is accurate near a multiple of ln(2).
constexpr double ln2_hi = 0x1.62e42fee00000p-1;
constexpr double ln2_lo = 0x1.a39ef35793c76p-33;
constexpr double reciprocal_factorial(int n) {
  double f=1;
  for (int i=2;i<=n;++i) f*=i;
  return 1/f;
}

// Compile-time degrees prevent factorial evaluation inside the hot loop.
template<int degree, int step, bool reciprocal=false, class D>
PLUSS_MATH_INLINE void horner(D& p, const D& t) {
  if constexpr (degree>=2) {
    constexpr double c=reciprocal ? 1./degree : reciprocal_factorial(degree);
    p=c+t*p;
    horner<degree-step,step,reciprocal>(p,t);
  }
}

// Test the mask once per register. Only inspect individual lanes on the
// exceptional path. Comparison masks contain all ones for true lanes.
#if defined(__x86_64__)
__attribute__((target("avx512f")))
inline bool all_valid512(const void* mask) {
  const auto v=_mm512_loadu_si512(mask);
  return _mm512_test_epi32_mask(v,v)==0xffff;
}
__attribute__((target("avx2")))
inline bool all_valid256(const void* mask) {
  return _mm256_movemask_epi8(_mm256_loadu_si256(static_cast<const __m256i*>(mask)))==-1;
}
#endif

template<class I>
PLUSS_MATH_INLINE bool all_valid(const I& mask) {
#if defined(__x86_64__)
  if constexpr (sizeof(I)==64) return all_valid512(&mask);
  if constexpr (sizeof(I)==32) return all_valid256(&mask);
#endif
  const I full=~I{};
  return std::memcmp(&mask,&full,sizeof(I))==0;
}

// Isolate libm calls and variable lane indexing from the hot vector loop.
// Preserve source lanes when the caller requests an in-place operation.
template<Op op, class V, class I, class T>
__attribute__((noinline))
void repair(const V& src,const I& valid,const V& y,T* out) {
  for (unsigned j=0;j<sizeof(V)/sizeof(T);++j)
    out[j]=valid[j] ? y[j] : scalar<op>(src[j]);
}

template<int j,class F>
PLUSS_MATH_INLINE void log_pairs(F& p,const F& r,const F& t) {
  if constexpr (j>=3) {
    p=(1.f/j-r*(1.f/(j+1)))+t*p;
    log_pairs<j-2>(p,r,t);
  }
}

// Native-width FP32 polynomials. Only exceptional lanes require libm.
template<Op op, int width>
PLUSS_MATH_INLINE void floats(const float* input,float* output,std::int64_t n) {
  constexpr int lanes=width/4;
  using F=typename simd::Block<float,width>::Value;
  using I=decltype(F{} < F{});
  std::int64_t i=0;
  for (; i+lanes<=n; i+=lanes) {
    F src;
    std::memcpy(&src,input+i,width);
    const I bits=std::bit_cast<I>(src);
    // Positive IEEE encodings are ordered like their magnitudes. Comparing
    // integer bits avoids scalar ordered comparisons under strict GCC FP.
    const I mag=bits & 0x7fffffff;
    I valid;
    F y;
    if constexpr (op==Op::exp) {
      valid=mag<=std::bit_cast<int>(87.f);
      const F x=valid ? src : 0.f;
      const F encoded=x*0x1.715476p0f+0x1.8p23f;
      const F k=encoded-0x1.8p23f;
      const F r=(x-k*0.693145751953125f)-k*1.4286068203094172e-6f;
      const F scale=std::bit_cast<F>((std::bit_cast<I>(encoded)-0x4b400000+127)<<23);
      const F t=r*r;
      const F a=1.f/2+r*(1.f/6);
      const F b=1.f/24+r*(1.f/120);
      const F c=1.f/720+r*(1.f/5040)+t*(1.f/40320);
      y=scale*(1.f+(r+t*(a+t*(b+t*c))));
    } else if constexpr (op==Op::log) {
      valid=(bits>=0x00800000)&(bits<0x7f800000);
      const I normalized=valid ? bits : 0x3f800000;
      const I power=(normalized-0x3f3504f3)>>23;
      const F r=std::bit_cast<F>(normalized-(power<<23))-1.f;
      const F e=__builtin_convertvector(power,F);
      // log(1+r), |r| <= sqrt(2)-1. Pair terms to shorten the dependency chain.
      const F t=r*r;
      F p=1.f/19-r*(1.f/20);
      log_pairs<17>(p,r,t);
      y=e*0.693145751953125f+(r+(t*(-.5f+r*p)+e*1.4286068203094172e-6f));
    } else {
      valid=mag<=std::bit_cast<int>(2.35f);
      if constexpr (op==Op::cos) valid &= (mag<std::bit_cast<int>(1.5707f))|(mag>std::bit_cast<int>(1.5709f));
      const F a=std::bit_cast<F>(mag & valid);
      const auto flip=mag>std::bit_cast<int>(0.7853981633974483f);
      const F r=flip ? ((1.570796251296997f-a)+7.549789415861596e-8f) : a;
      const F t=-r*r;
      const F sine=r+r*t*((1.f/6+t*(1.f/120))+t*t*(1.f/5040+t*(1.f/362880)));
      const F cosine=1.f+t*((.5f+t*(1.f/24))+t*t*(1.f/720+t*(1.f/40320+t*(1.f/3628800))));
      if constexpr (op==Op::sin) {
        const F abs_sin=flip ? cosine : sine;
        y=std::bit_cast<F>(std::bit_cast<I>(abs_sin)^(bits & (-2147483647-1)));
      } else y=flip ? sine : cosine;
    }
    if (all_valid(valid)) [[likely]] std::memcpy(output+i,&y,width);
    else repair<op>(src,valid,y,output+i);
  }
  for (;i<n;++i) output[i]=scalar<op>(input[i]);
}

template<Op op, class T, int width>
PLUSS_MATH_INLINE void blocks(const T* input, T* output, std::int64_t n) {
  static_assert(op!=Op::sqrt);
  if constexpr (sizeof(T)==4 && op!=Op::tanh) return floats<op,width>(input,output,n);
  constexpr int lanes=width/8;
  using D = typename simd::Block<double,width>::Value;
  typedef long long I __attribute__((vector_size(width)));
  typedef T V __attribute__((vector_size(lanes*sizeof(T))));
  std::int64_t i=0;
  for (;i+lanes<=n;i+=lanes) {
    V src;
    std::memcpy(&src,input+i,sizeof(src));
    D x=__builtin_convertvector(src,D);
    D y{};
    const I raw=std::bit_cast<I>(x);
    const I mag=raw & 0x7fffffffffffffffLL;
    // Deduce the comparison mask. GCC can discard the dependent vector_size
    // attribute of a local typedef during reference template deduction.
    auto valid=mag<=std::bit_cast<long long>(700.);
    if constexpr (op==Op::log) {
      // m in [0.75,1.5), |z| <= 0.2. Sum the odd atanh series through z^23.
      valid=(raw>=0x0010000000000000LL)&(raw<0x7ff0000000000000LL);
      x=valid ? x : 1.;
      const I bits=std::bit_cast<I>(x);
      const I e=(bits-0x3fe8000000000000LL)>>52;
      const D m=std::bit_cast<D>(bits-(e<<52));
      const D z=(m-1.)/(m+1.), t=z*z;
      D p=D{}+1./23.;
      horner<21,2,true>(p,t);
      const D power=__builtin_convertvector(e,D);
      y=power*ln2_hi+(2.*z+(power*ln2_lo+2.*z*t*p));
    } else if constexpr (op==Op::sin || op==Op::cos) {
      // Reflect cosine about pi/2 using a split constant. In the
      // cancellation region the first subtraction is exact (Sterbenz).
      valid=mag<=std::bit_cast<long long>(2.);
      x=valid ? x : 0.;
      if constexpr (op==Op::cos) {
        const D a=std::bit_cast<D>(mag & valid);
        x=(0x1.921fb54442d18p+0-a)+0x1.1a62633145c07p-54;
      }
      D t=-x*x;
      D p=D{}+reciprocal_factorial(23);
      horner<21,2>(p,t);
      y=x*(1.+t*p);
    } else {
      constexpr bool hyper=op==Op::tanh;
      if constexpr (hyper) valid=mag<=std::bit_cast<long long>(20.);
      D a=std::bit_cast<D>((hyper ? mag : raw) & valid);
      if constexpr (hyper) a*=2.;
      // Rounding bias also puts the integer exponent in the low mantissa.
      constexpr double bias=0x1.8p52;
      const D encoded=a*0x1.71547652b82fep+0+bias;
      const D k=encoded-bias;
      const I exponent=std::bit_cast<I>(encoded)-0x4338000000000000LL;
      const D scale=std::bit_cast<D>((exponent+1023LL)<<52);
      const D r=(a-k*ln2_hi)-k*ln2_lo;
      D p=D{}+reciprocal_factorial(14);
      horner<13,1>(p,r);
      const D residual=r*(1.+r*p);
      if constexpr (hyper) {
        const D em1=(scale-1.)+scale*residual;
        const D magnitude=em1/(em1+2.);
        y=std::bit_cast<D>(std::bit_cast<I>(magnitude) | (raw & (-0x7fffffffffffffffLL-1)));
      } else y=scale*(1.+residual);
    }
    V result=__builtin_convertvector(y,V);
    if (all_valid(valid)) [[likely]] std::memcpy(output+i,&result,sizeof(result));
    else repair<op>(src,valid,result,output+i);
  }
  for (;i<n;++i) output[i]=scalar<op>(input[i]);
}
#undef PLUSS_MATH_INLINE
#if defined(__x86_64__)
template<Op op, class T>
__attribute__((target("avx2"),noinline))
void avx2(const T* a,T* b,std::int64_t n) {
  if constexpr (op==Op::sqrt) {
    constexpr int lanes=32/sizeof(T);
    std::int64_t i=0;
    for (;i+lanes<=n;i+=lanes) {
      if constexpr (sizeof(T)==4) _mm256_storeu_ps(b+i,_mm256_sqrt_ps(_mm256_loadu_ps(a+i)));
      else _mm256_storeu_pd(b+i,_mm256_sqrt_pd(_mm256_loadu_pd(a+i)));
    }
    for (;i<n;++i) b[i]=std::sqrt(a[i]);
  } else blocks<op,T,32>(a,b,n);
}
// A reciprocal-square-root seed gives 14 accurate bits. Refine both the
// root and its half reciprocal together, then use the fused residual to
// correct the root. Use hardware sqrt outside a safe normal range.
__attribute__((target("avx512f"),always_inline))
inline __m512d sqrt_refined(__m512d x) {
  const auto valid=_mm512_cmp_pd_mask(x,_mm512_set1_pd(0x1p-960),_CMP_GE_OQ) &
                   _mm512_cmp_pd_mask(x,_mm512_set1_pd(0x1p960),_CMP_LE_OQ);
  if (valid!=255) return _mm512_sqrt_pd(x);
  const auto half=_mm512_set1_pd(.5);
  const auto inv=_mm512_rsqrt14_pd(x);
  auto y=_mm512_mul_pd(inv,x);
  auto h=_mm512_mul_pd(inv,half);
  const auto correction=_mm512_fnmadd_pd(y,h,half);
  y=_mm512_fmadd_pd(y,correction,y);
  h=_mm512_fmadd_pd(h,correction,h);
  // A single correction can miss the nearest FP64 by one ULP.
  const auto next=_mm512_fnmadd_pd(y,h,half);
  h=_mm512_fmadd_pd(h,next,h);
  y=_mm512_fmadd_pd(y,next,y);
  return _mm512_fmadd_pd(_mm512_fnmadd_pd(y,y,x),h,y);
}
template<Op op, class T>
__attribute__((target("avx512f"),noinline))
void avx512(const T* a,T* b,std::int64_t n) {
  if constexpr (op==Op::sqrt) {
    constexpr int lanes=64/sizeof(T);
    std::int64_t i=0;
    for (;i+lanes<=n;i+=lanes) {
      if constexpr (sizeof(T)==4) _mm512_storeu_ps(b+i,_mm512_sqrt_ps(_mm512_loadu_ps(a+i)));
      else _mm512_storeu_pd(b+i,sqrt_refined(_mm512_loadu_pd(a+i)));
    }
    for (;i<n;++i) b[i]=std::sqrt(a[i]);
  } else blocks<op,T,64>(a,b,n);
}
#endif
#endif

template<Op op, class T>
dispatch::Route apply_with_route(const T* a,T* b,std::int64_t n) {
#if (defined(__GNUC__) || defined(__clang__)) && (defined(__x86_64__) || defined(__aarch64__))
  if (n>=8 && std::fegetround()==FE_TONEAREST) {
    const auto route=dispatch::arithmetic().selected.route;
#if defined(__x86_64__)
    if (route==dispatch::Route::Avx512) { avx512<op>(a,b,n); return route; }
    if (route==dispatch::Route::Avx2) { avx2<op>(a,b,n); return route; }
#else
    if (route==dispatch::Route::Neon || route==dispatch::Route::Accelerate)
    {
      if constexpr (op==Op::sqrt) {
        constexpr int lanes=16/sizeof(T);
        std::int64_t i=0;
        for (;i+lanes<=n;i+=lanes) {
          if constexpr (sizeof(T)==4) vst1q_f32(b+i,vsqrtq_f32(vld1q_f32(a+i)));
          else vst1q_f64(b+i,vsqrtq_f64(vld1q_f64(a+i)));
        }
        for (;i<n;++i) b[i]=std::sqrt(a[i]);
      } else blocks<op,T,16>(a,b,n);
      return dispatch::Route::Neon;
    }
#endif
  }
#endif
  for (std::int64_t i=0;i<n;++i) b[i]=scalar<op>(a[i]);
  return dispatch::Route::Baseline;
}

template<Op op, class T>
void apply(const T* a,T* b,std::int64_t n) {
  (void)apply_with_route<op>(a,b,n);
}
} // namespace pluss::codem::native::cpu::math_span
