#include "CpuDispatch.h"
#if defined(__x86_64__) && (defined(__GNUC__) || defined(__clang__))
#include <immintrin.h>
#endif
#include "CodeM/core/Complex.h"
#include "CodeM/native/cpu/UnaryFastOps.h"

#include "CodeM/core/Errors.h"
#include "CodeM/core/Float8.h"
#include "CodeM/core/Half.h"
#include "CodeM/core/SeriesIterator.h"
#include "MSharp/Parallel.h"

#include <algorithm>
#include <cmath>
#include <type_traits>
#if defined(__APPLE__) && defined(PLUSS_HAS_ACCELERATE) && (PLUSS_HAS_ACCELERATE == 1)
#include <Accelerate/Accelerate.h>
#endif

namespace pluss::codem::native::cpu {

template <class Fn>
static inline void for_each_chunk_(std::int64_t n, Fn&& fn) {
  constexpr std::int64_t kParallelThreshold = (1LL << 20); // 1M elems
  if (n < kParallelThreshold) {
    fn(0, n);
    return;
  }
  const std::int64_t grain = std::max<std::int64_t>(1LL << 17, n / 32);
  pluss::msharp::parallel_for(0, n, grain, [&](std::int64_t b0, std::int64_t b1) { fn(b0, b1); });
}

static bool fast_contiguous_unary_ok_(const Series& a, const Series& out) {
  if (!(a.is_contiguous() && out.is_contiguous() && a.numel() == out.numel())) return false;
  if (a.sizes().size() != out.sizes().size()) return false;
  return std::equal(a.sizes().begin(), a.sizes().end(), out.sizes().begin());
}

#if defined(__x86_64__) && (defined(__GNUC__) || defined(__clang__))
template<class T>
__attribute__((target("avx2")))
static void real_relu(const T* src,T* dst,std::int64_t n) {
  constexpr std::int64_t lanes=32/sizeof(T);
  std::int64_t i=0;
  for (;i+lanes<=n;i+=lanes) {
    // Keep unordered lanes and positive values, clear both signs of zero.
    if constexpr (sizeof(T)==4) {
      const auto x=_mm256_loadu_ps(src+i);
      _mm256_storeu_ps(dst+i,_mm256_and_ps(x,_mm256_cmp_ps(x,_mm256_setzero_ps(),_CMP_NLE_UQ)));
    } else {
      const auto x=_mm256_loadu_pd(src+i);
      _mm256_storeu_pd(dst+i,_mm256_and_pd(x,_mm256_cmp_pd(x,_mm256_setzero_pd(),_CMP_NLE_UQ)));
    }
  }
  for (;i<n;++i) dst[i]=src[i]<=0 ? T(0) : src[i];
}

template<class T>
__attribute__((target("avx2")))
static void signed_relu(const T* src,T* dst,std::int64_t n) {
  constexpr std::int64_t lanes=32/sizeof(T);
  std::int64_t i=0;
  const auto zero=_mm256_setzero_si256();
  for (;i+lanes<=n;i+=lanes) {
    const auto x=_mm256_loadu_si256(reinterpret_cast<const __m256i*>(src+i));
    __m256i y;
    if constexpr (sizeof(T)==1) y=_mm256_max_epi8(x,zero);
    else if constexpr (sizeof(T)==2) y=_mm256_max_epi16(x,zero);
    else if constexpr (sizeof(T)==4) y=_mm256_max_epi32(x,zero);
    else y=_mm256_and_si256(x,_mm256_cmpgt_epi64(x,zero));
    _mm256_storeu_si256(reinterpret_cast<__m256i*>(dst+i),y);
  }
  for (;i<n;++i) dst[i]=std::max(T{},src[i]);
}
#endif

template <class T>
static void relu_loop(const Series& a, Series& out) {
  if (fast_contiguous_unary_ok_(a, out)) {
    const auto n = out.numel();
    auto* op = reinterpret_cast<T*>(out.raw_data());
    const auto* ap = reinterpret_cast<const T*>(a.raw_data());
#if defined(__x86_64__) && (defined(__GNUC__) || defined(__clang__))
    {
      const auto route=dispatch::arithmetic().selected.route;
      if (route==dispatch::Route::Avx2 || route==dispatch::Route::Avx512) {
        for_each_chunk_(n,[&](auto first,auto end) {
          if constexpr (std::is_integral_v<T>) signed_relu(ap+first,op+first,end-first);
          else real_relu(ap+first,op+first,end-first);
        });
        return;
      }
    }
#endif
    for_each_chunk_(n, [&](std::int64_t b0, std::int64_t b1) {
#if defined(__clang__)
#pragma clang loop vectorize(enable)
#pragma clang loop interleave(enable)
#endif
      for (std::int64_t i = b0; i < b1; ++i) {
        const T x = ap[i];
        op[i] = (x > static_cast<T>(0) || x != x) ? x : static_cast<T>(0);  // NaN passes through
      }
    });
    return;
  }
  SeriesIterator it = SeriesIterator::unary(a, out);
  auto* op = reinterpret_cast<T*>(out.raw_data());
  const auto* ap = reinterpret_cast<const T*>(a.raw_data());
  it.for_each_index([&](std::int64_t lin, std::int64_t ao, std::int64_t, std::int64_t) {
    const T x = ap[ao];
    op[lin] = x <= T(0) ? T(0) : x;
  });
}

// Positive numbers keep their encoding. Preserve negative NaNs, including
// E4M3FN's single NaN magnitude. Convert negative zero to positive zero.
template<class T, unsigned infinity>
static bool relu_bits(const Series& a,Series& out) {
  if (!a.is_contiguous() || !out.is_contiguous() || a.numel()!=out.numel() ||
      a.scalar_type()!=out.scalar_type() ||
      dispatch::arithmetic().selected.route==dispatch::Route::Baseline) return false;
  const auto* x=reinterpret_cast<const T*>(a.raw_data());
  auto* y=reinterpret_cast<T*>(out.raw_data());
  constexpr unsigned sign=1u<<(8*sizeof(T)-1);
  for_each_chunk_(a.numel(),[&](auto first,auto last) {
    for (auto i=first;i<last;++i) {
      const unsigned bits=x[i].x;
      y[i].x=bits>=sign && bits<=sign+infinity ? 0 : bits;
    }
  });
  return true;
}

template<class C>
static void component_relu(const Series& a,Series& out) {
  using R=typename C::value_type;
  const auto* x=reinterpret_cast<const C*>(a.raw_data());
  auto* y=reinterpret_cast<C*>(out.raw_data());
  if (fast_contiguous_unary_ok_(a,out)) {
    const auto* src=reinterpret_cast<const R*>(x);
    auto* dst=reinterpret_cast<R*>(y);
    pluss::msharp::parallel_for(0,2*a.numel(),32768,[&](auto first,auto end) {
      for (auto i=first;i<end;++i) dst[i]=src[i]<=0 ? R(0) : src[i];
    });
    return;
  }
  SeriesIterator::unary(a,out).for_each_index([&](auto,auto i,auto,auto j) {
    y[j]=C(x[i].real()<=0 ? R(0) : x[i].real(),x[i].imag()<=0 ? R(0) : x[i].imag());
  });
}

void relu(const Series& a, Series& out) {
  switch (a.scalar_type()) {
    case ScalarType::Complex64: return component_relu<Complex64>(a,out);
    case ScalarType::Complex128: return component_relu<Complex128>(a,out);
    case ScalarType::Int8: relu_loop<std::int8_t>(a,out); return;
    case ScalarType::Int16: relu_loop<std::int16_t>(a,out); return;
    case ScalarType::Int32: relu_loop<std::int32_t>(a,out); return;
    case ScalarType::Int64: relu_loop<std::int64_t>(a,out); return;
    case ScalarType::Float64: relu_loop<double>(a, out); return;
    case ScalarType::Float32: relu_loop<float>(a, out); return;
    case ScalarType::Float16: {
      if (relu_bits<Float16,0x7c00>(a,out)) return;
      SeriesIterator it = SeriesIterator::unary(a, out);
      auto* op = reinterpret_cast<Float16*>(out.raw_data());
      const auto* ap = reinterpret_cast<const Float16*>(a.raw_data());
      it.for_each_index([&](std::int64_t lin, std::int64_t ao, std::int64_t, std::int64_t) {
        const float x = float16_to_float(ap[ao]);
        op[lin] = float16_from_float(x <= 0.0f ? 0.0f : x);
      });
      return;
    }
    case ScalarType::BFloat16: {
      if (relu_bits<BFloat16,0x7f80>(a,out)) return;
      SeriesIterator it = SeriesIterator::unary(a, out);
      auto* op = reinterpret_cast<BFloat16*>(out.raw_data());
      const auto* ap = reinterpret_cast<const BFloat16*>(a.raw_data());
      it.for_each_index([&](std::int64_t lin, std::int64_t ao, std::int64_t, std::int64_t) {
        const float x = bfloat16_to_float(ap[ao]);
        op[lin] = bfloat16_from_float(x <= 0.0f ? 0.0f : x);
      });
      return;
    }
    case ScalarType::Float8E4M3FN:
    case ScalarType::Float8E5M2: {
      if (a.scalar_type()==ScalarType::Float8E4M3FN ? relu_bits<Float8E4M3FN,0x7e>(a,out)
                                                   : relu_bits<Float8E5M2,0x7c>(a,out)) return;
      SeriesIterator it = SeriesIterator::unary(a, out);
      if (a.scalar_type() == ScalarType::Float8E4M3FN) {
        auto* op = reinterpret_cast<Float8E4M3FN*>(out.raw_data());
        const auto* ap = reinterpret_cast<const Float8E4M3FN*>(a.raw_data());
        it.for_each_index([&](std::int64_t lin, std::int64_t ao, std::int64_t, std::int64_t) {
          const float x = float8e4m3fn_to_float(ap[ao]);
          op[lin] = float8e4m3fn_from_float(x <= 0.0f ? 0.0f : x);
        });
      } else {
        auto* op = reinterpret_cast<Float8E5M2*>(out.raw_data());
        const auto* ap = reinterpret_cast<const Float8E5M2*>(a.raw_data());
        it.for_each_index([&](std::int64_t lin, std::int64_t ao, std::int64_t, std::int64_t) {
          const float x = float8e5m2_to_float(ap[ao]);
          op[lin] = float8e5m2_from_float(x <= 0.0f ? 0.0f : x);
        });
      }
      return;
    }
    default: break;
  }
  throw_error("relu: dtype not implemented");
}

} // namespace pluss::codem::native::cpu
