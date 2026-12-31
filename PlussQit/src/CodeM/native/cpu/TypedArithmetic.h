#pragma once
#include "CodeM/core/Half.h"
#include "CodeM/core/Complex.h"
#include "CodeM/native/cpu/CpuDispatch.h"
#include <array>
#include <algorithm>
#include <cfenv>
#include <type_traits>

#if defined(__x86_64__) && (defined(__GNUC__) || defined(__clang__))
#include <immintrin.h>
#elif defined(__aarch64__) && defined(__ARM_NEON)
#include <arm_neon.h>
#endif

namespace pluss::codem::native::cpu::typed {

enum class Op { Add, Sub, Mul, Mask };

template<Op op, class T>
inline T apply(T a, T b) {
  if constexpr (op == Op::Add) return a + b;
  if constexpr (op == Op::Sub) return a - b;
  if constexpr (op == Op::Mask) {
    // A minimum handles canonical 0/1 masks and arbitrary nonzero bytes.
    return std::min(std::min(a,b),T(1));
  }
  return a * b;
}

template<class T, Op op>
inline T scalar(T a, T b) {
  if constexpr (op==Op::Mask) {
    static_assert(std::is_same_v<T,std::uint8_t>);
    return apply<op>(a,b);
  } else if constexpr (std::is_integral_v<T>) {
    // Keep narrow products out of signed integer promotion, including UInt16.
    using U = std::conditional_t<(sizeof(T) < 4), std::uint32_t, std::make_unsigned_t<T>>;
    return static_cast<T>(apply<op>(U(a), U(b)));
  } else if constexpr (std::is_same_v<T, Float16>) {
    return float16_from_float(apply<op>(float16_to_float(a), float16_to_float(b)));
  } else if constexpr (std::is_same_v<T, BFloat16>) {
    return bfloat16_from_float(apply<op>(bfloat16_to_float(a), bfloat16_to_float(b)));
  } else if constexpr (std::is_same_v<T, Float8E4M3FN>) {
    return float8e4m3fn_from_float(apply<op>(float8e4m3fn_to_float(a), float8e4m3fn_to_float(b)));
  } else if constexpr (std::is_same_v<T, Float8E5M2>) {
    return float8e5m2_from_float(apply<op>(float8e5m2_to_float(a), float8e5m2_to_float(b)));
  } else return apply<op>(a, b);
}

template<class T, Op op>
inline void loop(const T* x, const T* y, T* z, std::int64_t n) {
  for (std::int64_t i=0; i<n; ++i) z[i] = scalar<T,op>(x[i], y[i]);
}

// Amortize the existing FP8 conversion policy over long, repeated spans.
// Each table costs 64 KiB and is built only on first use of its operation.
template<class T, Op op>
void fp8(const T* x, const T* y, T* z, std::int64_t n) {
  if (n < 65536 || std::fegetround() != FE_TONEAREST) return loop<T,op>(x,y,z,n);
  static const auto table = [] {
    std::array<T,65536> entries;
    std::fenv_t env;
    std::feholdexcept(&env);
    for (unsigned i=0; i<entries.size(); ++i)
      entries[i] = scalar<T,op>(T{std::uint8_t(i>>8)}, T{std::uint8_t(i)});
    std::fesetenv(&env);
    return entries;
  }();
  for (std::int64_t i=0; i<n; ++i) z[i] = table[(unsigned(x[i].x)<<8) | y[i].x];
}

#if defined(__x86_64__) && (defined(__GNUC__) || defined(__clang__))
template<class T, Op op>
__attribute__((target("avx2")))
void avx2(const T* x, const T* y, T* z, std::int64_t n) {
  for (std::int64_t i=0; i<n; ++i) z[i] = scalar<T,op>(x[i], y[i]);
}

template<class T, Op op>
__attribute__((target("avx512f")))
void avx512(const T* x, const T* y, T* z, std::int64_t n) {
  for (std::int64_t i=0; i<n; ++i) z[i] = scalar<T,op>(x[i], y[i]);
}

// AVX-512F alone does not include byte or word arithmetic. Dispatch
// separately so Skylake-class and newer hosts can use all 64 bytes.
template<class T,Op op>
__attribute__((target("avx512f,avx512bw")))
void narrow_integer(const T* x,const T* y,T* z,std::int64_t n) {
  static_assert(std::is_integral_v<T> && sizeof(T)<=2);
  constexpr auto lanes=64/sizeof(T);
  std::int64_t i=0;
  for (;i+std::int64_t(lanes)<=n;i+=lanes) {
    auto a=_mm512_loadu_si512(x+i), b=_mm512_loadu_si512(y+i);
    __m512i result;
    if constexpr (op==Op::Mask) {
      result=_mm512_min_epu8(_mm512_min_epu8(a,b),_mm512_set1_epi8(1));
    } else if constexpr (op==Op::Add) {
      result=sizeof(T)==1 ? _mm512_add_epi8(a,b) : _mm512_add_epi16(a,b);
    } else if constexpr (op==Op::Sub) {
      result=sizeof(T)==1 ? _mm512_sub_epi8(a,b) : _mm512_sub_epi16(a,b);
    } else {
      static_assert(sizeof(T)==2);
      result=_mm512_mullo_epi16(a,b);
    }
    _mm512_storeu_si512(z+i,result);
  }
  if (i<n) loop<T,op>(x+i,y+i,z+i,n-i);
}

template<Op op>
__attribute__((target("avx2,f16c")))
void half_span(const Float16* x, const Float16* y, Float16* z, std::int64_t n) {
  std::int64_t i=0;
  for (; i+8<=n; i+=8) {
    auto a = _mm256_cvtph_ps(_mm_loadu_si128(reinterpret_cast<const __m128i*>(x+i)));
    auto b = _mm256_cvtph_ps(_mm_loadu_si128(reinterpret_cast<const __m128i*>(y+i)));
    __m256 r;
    if constexpr (op == Op::Add) r = _mm256_add_ps(a,b);
    if constexpr (op == Op::Sub) r = _mm256_sub_ps(a,b);
    if constexpr (op == Op::Mul) r = _mm256_mul_ps(a,b);
    auto bits = _mm256_cvtps_ph(r,_MM_FROUND_TO_NEAREST_INT);
    _mm_storeu_si128(reinterpret_cast<__m128i*>(z+i),bits);
  }
  loop<Float16,op>(x+i,y+i,z+i,n-i);
}
#elif defined(__aarch64__) && defined(__ARM_NEON)
template<Op op>
void half_span(const Float16* x, const Float16* y, Float16* z, std::int64_t n) {
  std::int64_t i=0;
  for (; i+4<=n; i+=4) {
    uint16x4_t lhs, rhs;
    std::memcpy(&lhs,x+i,sizeof(lhs));
    std::memcpy(&rhs,y+i,sizeof(rhs));
    auto a = vcvt_f32_f16(vreinterpret_f16_u16(lhs));
    auto b = vcvt_f32_f16(vreinterpret_f16_u16(rhs));
    float32x4_t r;
    if constexpr (op == Op::Add) r = vaddq_f32(a,b);
    if constexpr (op == Op::Sub) r = vsubq_f32(a,b);
    if constexpr (op == Op::Mul) r = vmulq_f32(a,b);
    auto bits = vcvt_f16_f32(r);
    std::memcpy(z+i,&bits,sizeof(bits));
  }
  loop<Float16,op>(x+i,y+i,z+i,n-i);
}
#endif

template<class T, Op op>
void complex_span(const T* x, const T* y, T* z, std::int64_t n) {
  using R = typename T::value_type;
  const auto& ops = dispatch::arithmetic();
  const auto& spans = [&]() -> const dispatch::SpanOps<R>& {
    if constexpr (sizeof(R)==4) return ops.f32;
    else return ops.f64;
  }();
  auto fn = op == Op::Add ? spans.add : spans.sub;
  fn(reinterpret_cast<const R*>(x),reinterpret_cast<const R*>(y),reinterpret_cast<R*>(z),2*n);
}

template<class T, Op op>
inline dispatch::Binary<T> select() {
  const auto& ops = dispatch::arithmetic();
  if constexpr (std::is_floating_point_v<T>) {
    const auto& spans = [&]() -> const dispatch::SpanOps<T>& {
      if constexpr (std::is_same_v<T,float>) return ops.f32;
      else return ops.f64;
    }();
    return op == Op::Add ? spans.add : op == Op::Sub ? spans.sub : spans.mul;
  }
  if constexpr (std::is_same_v<T,Complex64> || std::is_same_v<T,Complex128>) {
    if constexpr (op == Op::Add || op == Op::Sub) return complex_span<T,op>;
  }
  if constexpr (std::is_same_v<T,Float8E4M3FN> || std::is_same_v<T,Float8E5M2>) return fp8<T,op>;
  const auto route = ops.selected.route;
#if defined(__x86_64__) && (defined(__GNUC__) || defined(__clang__))
  if (route==dispatch::Route::Avx512 || route==dispatch::Route::Avx2) {
    if constexpr (std::is_same_v<T,Float16>)
      if (dispatch::capabilities().f16c) return half_span<op>;
    // The Windows compiler's 256-bit loop outperformed explicit BW
    // loads and stores in the matched x64 qualification.
#if !defined(_WIN32)
    if constexpr (std::is_integral_v<T> && sizeof(T)<=2 && (op!=Op::Mul || sizeof(T)==2))
      if (route==dispatch::Route::Avx512 && dispatch::capabilities().avx512bw) return narrow_integer<T,op>;
#endif
    if (route==dispatch::Route::Avx512) return avx512<T,op>;
    return avx2<T,op>;
  }
#elif defined(__aarch64__) && defined(__ARM_NEON)
  if constexpr (std::is_same_v<T,Float16>)
    if ((route==dispatch::Route::Neon || route==dispatch::Route::Accelerate) &&
        std::fegetround()==FE_TONEAREST) return half_span<op>;
#endif
  return loop<T,op>;
}
} // namespace pluss::codem::native::cpu::typed
