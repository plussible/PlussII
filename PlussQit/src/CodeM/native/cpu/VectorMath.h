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
enum class Op { exp, log, sin, cos, tanh, sqrt, sigmoid };

// Apply the optional input transform in registers, before range checks.
struct Identity {
  template<class V> void operator()(V&) const {}
};

template<class T>
struct Affine {
  T scale,bias;
  template<class V>
  inline void operator()(V& x) const {
    // Eager Series multiplication rounds before the addition. In particular,
    // do not contract the two operations near a cancelling bias.
#if defined(__clang__)
#pragma clang fp contract(off)
    const V product=x*scale;
#elif defined(__GNUC__) && __GNUC__ >= 12
    const V product=__builtin_assoc_barrier(x*scale);
#else
    volatile V product=x*scale;
#endif
    x=product+bias;
  }
};

template<Op op, class T>
inline T scalar(T x) {
  // Some float libm implementations lose two ULP even in scalar tails.
  if constexpr (std::is_same_v<T,float> && op!=Op::sqrt)
    return static_cast<float>(scalar<op>(static_cast<double>(x)));
  if constexpr (op == Op::sigmoid) {
    const T z=std::exp(-std::abs(x));
    return (x<0 ? z : T(1))/(T(1)+z);
  }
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

// One unsigned interval test per lane. Combining two vector comparisons
// can force GCC to materialize and reassemble individual mask bits.
template<class I>
PLUSS_MATH_INLINE void normal_positive(const I& bits,I& valid) {
  using U=std::conditional_t<sizeof(bits[0])==4,std::uint32_t,std::uint64_t>;
  typedef U UV __attribute__((vector_size(sizeof(I))));
  constexpr U lo=sizeof(U)==4 ? U(0x00800000) : U(0x0010000000000000ULL);
  constexpr U hi=sizeof(U)==4 ? U(0x7f800000) : U(0x7ff0000000000000ULL);
  valid=std::bit_cast<I>((std::bit_cast<UV>(bits)-lo)<(hi-lo));
}

// Input is finite and bounded by the caller. Returning through a reference
// keeps vector arguments inside the selected ISA even on a baseline build.
template<bool outer_tanh=false,class F>
PLUSS_MATH_INLINE void exp_reduced(const F& x,F& result) {
  using I=decltype(F{} < F{});
  const F encoded=x*0x1.715476p0f+0x1.8p23f;
  const F k=encoded-0x1.8p23f;
  const F r=(x-k*0.693145751953125f)-k*1.4286068203094172e-6f;
  const F scale=std::bit_cast<F>((std::bit_cast<I>(encoded)-0x4b400000+127)<<23);
  const F t=r*r;
  if constexpr (outer_tanh) {
    // Interpolate the exp residual on [-.347,.347] with six Chebyshev
    // nodes. The outer transform attenuates its error for |x| > 1.
    const F a=.5f+r*.16666666681725f;
    const F b=.04166646401078555f+r*.008333310823923211f;
    const F c=.0013933751387987224f+r*.00019891103420544327f;
    result=scale*(1.f+(r+t*(a+t*(b+t*c))));
  } else {
    const F a=1.f/2+r*(1.f/6);
    const F b=1.f/24+r*(1.f/120);
    const F c=1.f/720+r*(1.f/5040)+t*(1.f/40320);
    result=scale*(1.f+(r+t*(a+t*(b+t*c))));
  }
}

template<bool split,class F,class I>
PLUSS_MATH_INLINE void tanh32(const I& bits,const I& mag,F& y) {
  // For |x| <= 1, interpolate (tanh(sqrt(t))/sqrt(t)-1)/t at eight
  // Chebyshev nodes, t=x². Larger values use 1-2/(1+exp(2|x|)).
  // Clamp before evaluating either polynomial, including for infinities.
  const I small=mag<=std::bit_cast<int>(1.f);
  // Uniform registers need only one approximation. Mixed registers stay
  // vectorized, with masked inputs to the polynomial on the inner interval.
  F positive{};
  if (!split || !all_valid(~small)) {
    const F u=std::bit_cast<F>(mag & small);
    const F t=u*u, q=t*t;
    const F p0=-0.333333331567f+t*0.133333106555f;
    const F p1=-0.0539634147544f+t*0.0218295488431f;
    const F p2=-0.00869784759281f+t*0.00320680338685f;
    const F p3=-0.000923500846348f+t*0.000142793187996f;
    const F inner=u+(u*t)*((p0+q*p1)+(q*q)*(p2+q*p3));
    positive=inner;
  }
  if (!split || !all_valid(small)) {
    F e;
    const F capped=mag>std::bit_cast<int>(10.f) ? 10.f : std::bit_cast<F>(mag);
    const F twice=capped+capped;
    exp_reduced<true>(twice,e);
    positive=small ? positive : 1.f-2.f/(1.f+e);
  }
  y=std::bit_cast<F>(std::bit_cast<I>(positive) | (bits & (-2147483647-1)));
}

// Native-width FP32 polynomials. Only exceptional lanes require libm.
template<Op op, int width,bool split=false,class Prepare>
PLUSS_MATH_INLINE void floats(const float* input,float* output,std::int64_t n,Prepare prepare) {
  constexpr int lanes=width/4;
  using F=typename simd::Block<float,width>::Value;
  using I=decltype(F{} < F{});
  std::int64_t i=0;
  for (; i+lanes<=n; i+=lanes) {
    F src;
    std::memcpy(&src,input+i,width);
    prepare(src);
    const I bits=std::bit_cast<I>(src);
    // Positive IEEE encodings are ordered like their magnitudes. Comparing
    // integer bits avoids scalar ordered comparisons under strict GCC FP.
    const I mag=bits & 0x7fffffff;
    I valid;
    F y;
    if constexpr (op==Op::exp || op==Op::sigmoid) {
      valid=mag<=std::bit_cast<int>(87.f);
      F x=valid ? src : 0.f;
      if constexpr (op==Op::sigmoid) x=-std::bit_cast<F>(mag & valid);
      exp_reduced(x,y);
      if constexpr (op==Op::sigmoid) y=((bits<0) ? y : 1.f)/(1.f+y);
    } else if constexpr (op==Op::tanh) {
      valid=mag<=0x7f800000;
      tanh32<split>(bits,mag,y);
    } else if constexpr (op==Op::log) {
      normal_positive(bits,valid);
      const I normalized=valid ? bits : 0x3f800000;
      const I power=(normalized-0x3f3504f3)>>23;
      const F r=std::bit_cast<F>(normalized-(power<<23))-1.f;
      const F e=__builtin_convertvector(power,F);
      // log(1+r), |r| <= sqrt(2)-1. Pair terms to shorten the dependency chain.
      const F t=r*r;
      // Chebyshev interpolation of (log1p(r)-r+r²/2)/r³ on
      // [sqrt(0.5)-1,sqrt(2)-1]. Pair adjacent powers before combining.
      const F p0=0.333333332812f-r*0.249999902750f;
      const F p1=0.200000100397f-r*0.166680015231f;
      const F p2=0.142865245478f-r*0.124507433209f;
      const F p3=0.110377833591f-r*0.106461916382f;
      const F p4=0.105308647389f-r*0.062015001190f;
      const F p=(p0+t*p1)+(t*t)*(p2+t*(p3+t*p4));
      y=e*0.693145751953125f+(r+(t*(-.5f+r*p)+e*1.4286068203094172e-6f));
    } else {
      valid=mag<=std::bit_cast<int>(2.35f);
      // Around pi/2 the high subtraction is exact. The low part
      // resolves the nearest FP32 inputs without a second range mask.
      const F a=std::bit_cast<F>(mag & valid);
      const auto flip=mag>std::bit_cast<int>(0.7853981633974483f);
      const F r=flip ? ((0x1.921fb6p0f-a)-0x1.777a5cp-25f) : a;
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
  for (;i<n;++i) {
    auto x=input[i];
    prepare(x);
    output[i]=scalar<op>(x);
  }
}

#if defined(__aarch64__)
// Chebyshev interpolation of (exp(r)-1-r)/r² on [-.347,.347] at ten
// nodes. Evaluate adjacent terms in parallel to shorten the FMA chain.
// Only normal-range inputs reach the exponent construction.
PLUSS_MATH_INLINE float64x2_t neon_exp64(float64x2_t x) {
  const auto bias=vdupq_n_f64(0x1.8p52);
  const auto encoded=vfmaq_n_f64(bias,x,0x1.71547652b82fep+0);
  const auto k=encoded-bias;
  const auto r=vfmsq_n_f64(vfmsq_n_f64(x,k,ln2_hi),k,ln2_lo);
  const auto t=r*r;
  const auto p0=vfmaq_n_f64(vdupq_n_f64(.5000000000000001),r,.16666666666666669);
  const auto p1=vfmaq_n_f64(vdupq_n_f64(.04166666666662374),r,.008333333333330032);
  const auto p2=vfmaq_n_f64(vdupq_n_f64(.0013888888917406447),r,.00019841269863201828);
  const auto p3=vfmaq_n_f64(vdupq_n_f64(2.4801520996825697e-5),r,2.7557268229963227e-6);
  const auto p4=vfmaq_n_f64(vdupq_n_f64(2.76202305675069e-7),r,2.5100494788905042e-8);
  const auto p=vfmaq_f64(p0,t,vfmaq_f64(p1,t,vfmaq_f64(p2,t,vfmaq_f64(p3,t,p4))));
  // The low 11 bits of the rounding bias are zero.
  const auto scale=vshlq_n_u64(vreinterpretq_u64_f64(encoded),52)+vdupq_n_u64(0x3ff0000000000000ULL);
  return vreinterpretq_f64_u64(scale)*(1.+vfmaq_f64(r,t,p));
}
#endif

template<Op op, class T, int width,class Prepare>
PLUSS_MATH_INLINE void blocks(const T* input,T* output,std::int64_t n,Prepare prepare) {
  static_assert(op!=Op::sqrt);
  if constexpr (sizeof(T)==4) {
    if constexpr (op==Op::tanh) {
      // Sample two adjacent registers once per span. On mixed data the
      // branch-free loop avoids two horizontal mask tests per vector.
      // This selects a schedule only. Both loops handle arbitrary lanes.
      if (n>=2*(width/4)) {
        using F=typename simd::Block<float,width>::Value;
        using Mask=decltype(F{} < F{});
        Mask a,b;
        std::memcpy(&a,input,width);
        std::memcpy(&b,input+width/4,width);
        const auto lo=(a & 0x7fffffff)<=std::bit_cast<int>(1.f);
        const auto hi=(b & 0x7fffffff)<=std::bit_cast<int>(1.f);
        if (all_valid(lo & hi) || all_valid(~(lo | hi)))
          return floats<op,width,true>(input,output,n,prepare);
      }
    }
    return floats<op,width>(input,output,n,prepare);
  }
  constexpr int lanes=width/8;
  using D = typename simd::Block<double,width>::Value;
  using I=decltype(D{} < D{});
  typedef T V __attribute__((vector_size(lanes*sizeof(T))));
  std::int64_t i=0;
#if defined(__aarch64__)
  if constexpr (op==Op::exp && std::is_same_v<T,double>) {
    // Interleave two independent registers and share their range check.
    for (;i+4<=n;i+=4) {
      D a=vld1q_f64(input+i), b=vld1q_f64(input+i+2);
      prepare(a);
      prepare(b);
      const auto limit=vdupq_n_u64(std::bit_cast<std::uint64_t>(700.));
      const auto good_a=vcleq_u64(vreinterpretq_u64_f64(vabsq_f64(a)),limit);
      const auto good_b=vcleq_u64(vreinterpretq_u64_f64(vabsq_f64(b)),limit);
      const bool ok=all_valid(good_a & good_b);
      const D ya=neon_exp64(vbslq_f64(good_a,a,vdupq_n_f64(0.)));
      const D yb=neon_exp64(vbslq_f64(good_b,b,vdupq_n_f64(0.)));
      if (ok) [[likely]] {
        vst1q_f64(output+i,ya);
        vst1q_f64(output+i+2,yb);
      } else {
        repair<op>(a,good_a,ya,output+i);
        repair<op>(b,good_b,yb,output+i+2);
      }
    }
  }
#endif
  for (;i+lanes<=n;i+=lanes) {
    V src;
    std::memcpy(&src,input+i,sizeof(src));
    prepare(src);
    D x=__builtin_convertvector(src,D);
    D y{};
    const I raw=std::bit_cast<I>(x);
    const I mag=raw & 0x7fffffffffffffffLL;
    I valid=mag<=std::bit_cast<std::int64_t>(700.);
    if constexpr (op==Op::log) {
      // m in [0.75,1.5), |z| <= 0.2. Sum the odd atanh series through z^23.
      normal_positive(raw,valid);
      x=valid ? x : 1.;
      const I bits=std::bit_cast<I>(x);
      const I e=(bits-0x3fe8000000000000LL)>>52;
      const D m=std::bit_cast<D>(bits-(e<<52));
      const D z=(m-1.)/(m+1.), t=z*z;
      D p=D{}+1./23.;
      horner<21,2,true>(p,t);
      // e is in [-1022,1024]. Encode it in the low bits of a biased
      // double to avoid scalar int64 conversions on AVX2 and AVX512F.
      const D power=std::bit_cast<D>(e+0x4338000000000000LL)-0x1.8p52;
      y=power*ln2_hi+(2.*z+(power*ln2_lo+2.*z*t*p));
    } else if constexpr (op==Op::sin || op==Op::cos) {
      // Reflect cosine about pi/2 using a split constant. In the
      // cancellation region the first subtraction is exact (Sterbenz).
      valid=mag<=std::bit_cast<std::int64_t>(2.);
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
      if constexpr (hyper) valid=mag<=std::bit_cast<std::int64_t>(20.);
      D a=std::bit_cast<D>((hyper ? mag : raw) & valid);
      if constexpr (hyper) a*=2.;
      if constexpr (op==Op::sigmoid) a=-std::bit_cast<D>(mag & valid);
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
      } else {
        y=scale*(1.+residual);
        if constexpr (op==Op::sigmoid) y=((raw<0) ? y : 1.)/(1.+y);
      }
    }
    V result=__builtin_convertvector(y,V);
    if (all_valid(valid)) [[likely]] std::memcpy(output+i,&result,sizeof(result));
    else repair<op>(src,valid,result,output+i);
  }
  for (;i<n;++i) {
    auto x=input[i];
    prepare(x);
    output[i]=scalar<op>(x);
  }
}
#undef PLUSS_MATH_INLINE
#if defined(__x86_64__)
template<Op op, class T,class Prepare>
__attribute__((target("avx2"),noinline))
void avx2(const T* a,T* b,std::int64_t n,Prepare prepare) {
  if constexpr (op==Op::sqrt) {
    constexpr int lanes=32/sizeof(T);
    std::int64_t i=0;
    for (;i+lanes<=n;i+=lanes) {
      if constexpr (sizeof(T)==4) _mm256_storeu_ps(b+i,_mm256_sqrt_ps(_mm256_loadu_ps(a+i)));
      else _mm256_storeu_pd(b+i,_mm256_sqrt_pd(_mm256_loadu_pd(a+i)));
    }
    for (;i<n;++i) b[i]=std::sqrt(a[i]);
  } else blocks<op,T,32>(a,b,n,prepare);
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
// Two intervals per octave from 1/8 to 12. Row zero stores the centers,
// rows 1..8 store ascending polynomial coefficients. Each column uses
// Chebyshev interpolation at the eight roots of T8 on its interval,
// rounded once to float. Below 1/8 use the odd degree-seven series at
// zero, and from 12 onwards the rounded result is one.
alignas(64) inline constexpr float tanh_segments[9][16]={
  {
    0.f, 1.56250000e-01f, 2.18750000e-01f, 3.12500000e-01f,
    4.37500000e-01f, 6.25000000e-01f, 8.75000000e-01f, 1.25000000e+00f,
    1.75000000e+00f, 2.50000000e+00f, 3.50000000e+00f, 5.00000000e+00f,
    7.00000000e+00f, 1.00000000e+01f, 0.f, 0.f,
  },
  {
    0.f, 1.54990733e-01f, 2.15326339e-01f, 3.02709728e-01f,
    4.11570042e-01f, 5.54599702e-01f, 7.03905582e-01f, 8.48283648e-01f,
    9.41375554e-01f, 9.86614287e-01f, 9.98177886e-01f, 9.99909222e-01f,
    9.99998331e-01f, 1.00000000e+00f, 1.00000000e+00f, 1.00000000e+00f,
  },
  {
    1.00000000e+00f, 9.75977898e-01f, 9.53634560e-01f, 9.08366799e-01f,
    8.30610096e-01f, 6.92419171e-01f, 5.04516900e-01f, 2.80414879e-01f,
    1.13812096e-01f, 2.65922286e-02f, 3.64088477e-03f, 1.81582189e-04f,
    3.32608965e-06f, 8.22907431e-09f, 0.f, 0.f,
  },
  {
    0.f, -1.51267529e-01f, -2.05342636e-01f, -2.74971485e-01f,
    -3.41854244e-01f, -3.84015471e-01f, -3.55132282e-01f, -2.37871408e-01f,
    -1.07139871e-01f, -2.62360964e-02f, -3.63428565e-03f, -1.81721654e-04f,
    -3.32898367e-06f, -8.83691431e-09f, 0.f, 0.f,
  },
  {
    -3.33333343e-01f, -3.01880896e-01f, -2.73662508e-01f, -2.19552398e-01f,
    -1.36173055e-01f, -1.78315192e-02f, 8.18073004e-02f, 1.08310848e-01f,
    6.29215240e-02f, 1.70208756e-02f, 2.41400581e-03f, 1.21055928e-04f,
    2.21802497e-06f, 5.62020785e-09f, 0.f, 0.f,
  },
  {
    0.f, 9.72112194e-02f, 1.27374262e-01f, 1.58117265e-01f,
    1.69995874e-01f, 1.37895882e-01f, 6.07958697e-02f, -1.25830648e-02f,
    -2.35237125e-02f, -8.05120636e-03f, -1.19748502e-03f, -5.97201542e-05f,
    -1.09439634e-06f, -2.02775574e-09f, 0.f, 0.f,
  },
  {
    1.33333340e-01f, 1.07248507e-01f, 8.49856734e-02f, 4.55063954e-02f,
    -6.11604936e-03f, -5.51427752e-02f, -5.88506199e-02f, -1.92024950e-02f,
    3.69692245e-03f, 2.85985763e-03f, 4.72135609e-04f, 2.40119771e-05f,
    4.40340159e-07f, 9.48028211e-10f, 0.f, 0.f,
  },
  {
    0.f, -5.23378365e-02f, -6.52626455e-02f, -7.23709613e-02f,
    -6.16218448e-02f, -2.40573082e-02f, 1.29550379e-02f, 1.50738060e-02f,
    2.08787108e-03f, -6.98054209e-04f, -1.57226896e-04f, -9.25655422e-06f,
    -1.70269786e-07f, -6.35086483e-10f, 0.f, 0.f,
  },
  {
    -5.39682545e-02f, -3.63816582e-02f, -2.23556869e-02f, -4.96600296e-05f,
    2.25602482e-02f, 2.95218602e-02f, 1.10897226e-02f, -4.46170894e-03f,
    -1.96242495e-03f, 6.31675284e-05f, 4.16896510e-05f, 2.55478312e-06f,
    4.71642707e-08f, 1.61757996e-10f, 0.f, 0.f,
  },
};

__attribute__((target("avx512f"),always_inline))
inline __m512 tanh_segments512(__m512 x) {
  const auto sign=_mm512_set1_epi32(-2147483647-1);
  const auto bits=_mm512_castps_si512(x);
  const auto mag=_mm512_andnot_si512(sign,bits);
  // Clamp before subtracting the bias. The top mantissa bit selects
  // the half octave. Coefficients stay in registers, without gathers.
  const auto base=_mm512_set1_epi32(0x3dc00000);
  const auto bounded=_mm512_min_epi32(mag,_mm512_set1_epi32(0x41400000));
  const auto index=_mm512_srli_epi32(_mm512_sub_epi32(_mm512_max_epi32(bounded,base),base),22);
  const auto center=_mm512_permutexvar_ps(index,_mm512_load_ps(tanh_segments[0]));
  const auto r=_mm512_sub_ps(_mm512_castsi512_ps(bounded),center);
  auto p=_mm512_permutexvar_ps(index,_mm512_load_ps(tanh_segments[8]));
  #pragma GCC unroll 7
  for (int j=7;j>=1;--j)
    p=_mm512_fmadd_ps(r,p,_mm512_permutexvar_ps(index,_mm512_load_ps(tanh_segments[j])));
  const auto y=_mm512_castsi512_ps(_mm512_or_si512(_mm512_and_si512(bits,sign),_mm512_castps_si512(p)));
  return _mm512_mask_mov_ps(y,_mm512_cmp_epu32_mask(mag,_mm512_set1_epi32(0x7f800000),_MM_CMPINT_GT),x);
}

template<Op op, class T,class Prepare>
__attribute__((target("avx512f"),noinline))
void avx512(const T* a,T* b,std::int64_t n,Prepare prepare) {
  if constexpr (op==Op::tanh && std::is_same_v<T,float>) {
    std::int64_t i=0;
    for (;i+16<=n;i+=16)
      _mm512_storeu_ps(b+i,tanh_segments512(_mm512_loadu_ps(a+i)));
    for (;i<n;++i) b[i]=scalar<op>(a[i]);
  } else if constexpr (op==Op::sqrt) {
    constexpr int lanes=64/sizeof(T);
    std::int64_t i=0;
    for (;i+lanes<=n;i+=lanes) {
      if constexpr (sizeof(T)==4) _mm512_storeu_ps(b+i,_mm512_sqrt_ps(_mm512_loadu_ps(a+i)));
      else _mm512_storeu_pd(b+i,sqrt_refined(_mm512_loadu_pd(a+i)));
    }
    for (;i<n;++i) b[i]=std::sqrt(a[i]);
  } else blocks<op,T,64>(a,b,n,prepare);
}
#endif
#endif

template<Op op, class T,class Prepare=Identity>
dispatch::Route apply_with_route(const T* a,T* b,std::int64_t n,Prepare prepare={}) {
  static_assert(op==Op::exp || std::is_same_v<Prepare,Identity>);
#if (defined(__GNUC__) || defined(__clang__)) && (defined(__x86_64__) || defined(__aarch64__))
  if (n>=8 && std::fegetround()==FE_TONEAREST) {
    const auto route=dispatch::arithmetic().selected.route;
#if defined(__x86_64__)
    if (route==dispatch::Route::Avx512) { avx512<op>(a,b,n,prepare); return route; }
    if (route==dispatch::Route::Avx2) { avx2<op>(a,b,n,prepare); return route; }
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
      } else blocks<op,T,16>(a,b,n,prepare);
      return dispatch::Route::Neon;
    }
#endif
  }
#endif
  for (std::int64_t i=0;i<n;++i) {
    auto x=a[i];
    prepare(x);
    b[i]=scalar<op>(x);
  }
  return dispatch::Route::Baseline;
}

template<Op op, class T>
void apply(const T* a,T* b,std::int64_t n) {
  (void)apply_with_route<op>(a,b,n);
}
} // namespace pluss::codem::native::cpu::math_span
