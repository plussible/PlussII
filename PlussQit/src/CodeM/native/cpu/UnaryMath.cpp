#include "NarrowMath.h"
#include <array>
#include "VectorMath.h"
#include "CodeM/core/Errors.h"
#include "CodeM/core/SeriesSlim.h"
#include "CodeM/core/ScalarType.h"
#include "CodeM/core/SeriesIterator.h"
#include "CodeM/core/Half.h"
#include "CodeM/core/Float8.h"
#include "CodeM/core/Complex.h"
#include "MSharp/Parallel.h"

#include <cmath>
#include <algorithm>
#include <limits>
#include <type_traits>
#if defined(__APPLE__) && defined(PLUSS_HAS_ACCELERATE) && (PLUSS_HAS_ACCELERATE == 1)
#include <Accelerate/Accelerate.h>
#endif

namespace pluss::codem::native::cpu {

template <class Fn>
static inline void for_each_chunk_(std::int64_t n, Fn&& fn) {
#if defined(__APPLE__) && defined(PLUSS_HAS_ACCELERATE) && (PLUSS_HAS_ACCELERATE == 1)
  constexpr std::int64_t kParallelThreshold = (1LL << 20); // 1M elems
  constexpr std::int64_t kMinGrain = 1LL << 17;
#else
  constexpr std::int64_t kParallelThreshold = (1LL << 14); // the loops are scalar here: a block of 8K elements is worth a thread
  constexpr std::int64_t kMinGrain = 1LL << 13;
#endif
  if (n < kParallelThreshold) {
    fn(0, n);
    return;
  }
  const std::int64_t grain = std::max<std::int64_t>(kMinGrain, n / 32);
  pluss::msharp::parallel_for(0, n, grain, [&](std::int64_t b0, std::int64_t b1) { fn(b0, b1); });
}

static bool fast_contiguous_unary_ok_(const Series& a, const Series& out) {
  if (!(a.is_contiguous() && out.is_contiguous() && a.numel() == out.numel())) return false;
  if (a.sizes().size() != out.sizes().size()) return false;
  return std::equal(a.sizes().begin(), a.sizes().end(), out.sizes().begin());
}

template <class InT, class OutT, class ToF, class FromF, class Fn>
static void unary_apply_convert(const Series& a, Series& out, ToF&& to_f, FromF&& from_f, Fn&& fn) {
  if (fast_contiguous_unary_ok_(a, out)) {
    const auto n = out.numel();
    auto* op = reinterpret_cast<OutT*>(out.raw_data());
    const auto* ap = reinterpret_cast<const InT*>(a.raw_data());
    // Each FP8 format has only 256 bit patterns. Decode, evaluate and
    // round each pattern once per operation instead of once per element.
    if constexpr (sizeof(InT)==1 && sizeof(OutT)==1) {
      if (n>=256 && std::fegetround()==FE_TONEAREST) {
        static const auto table=[&] {
          std::array<OutT,256> values{};
          for (int i=0;i<256;++i)
            values[i]=from_f(fn(to_f(InT{static_cast<std::uint8_t>(i)})));
          return values;
        }();
        for_each_chunk_(n,[&](auto first,auto end) {
          for (auto j=first;j<end;++j) op[j]=table[ap[j].x];
        });
        return;
      }
    }
    for_each_chunk_(n, [&](std::int64_t b0, std::int64_t b1) {
#if defined(__clang__)
#pragma clang loop vectorize(enable)
#pragma clang loop interleave(enable)
#endif
      for (std::int64_t i = b0; i < b1; ++i) {
        op[i] = from_f(fn(to_f(ap[i])));
      }
    });
    return;
  }
  SeriesIterator it = SeriesIterator::unary(a, out);
  auto* op = reinterpret_cast<OutT*>(out.raw_data());
  const auto* ap = reinterpret_cast<const InT*>(a.raw_data());
  it.for_each_index([&](std::int64_t, std::int64_t ao, std::int64_t, std::int64_t oo) {
    const float xf = to_f(ap[ao]);
    op[oo] = from_f(fn(xf));
  });
}

template <class T, class Fn>
static void unary_apply(const Series& a, Series& out, Fn&& fn) {
  if (fast_contiguous_unary_ok_(a, out)) {
    const auto n = out.numel();
    auto* op = reinterpret_cast<T*>(out.raw_data());
    const auto* ap = reinterpret_cast<const T*>(a.raw_data());
    for_each_chunk_(n, [&](std::int64_t b0, std::int64_t b1) {
#if defined(__clang__)
#pragma clang loop vectorize(enable)
#pragma clang loop interleave(enable)
#endif
      for (std::int64_t i = b0; i < b1; ++i) {
        op[i] = fn(ap[i]);
      }
    });
    return;
  }
  SeriesIterator it = SeriesIterator::unary(a, out);
  auto* op = reinterpret_cast<T*>(out.raw_data());
  const auto* ap = reinterpret_cast<const T*>(a.raw_data());
  it.for_each_index([&](std::int64_t, std::int64_t ao, std::int64_t, std::int64_t oo) {
    op[oo] = fn(ap[ao]);
  });
}

#if defined(__APPLE__) && defined(PLUSS_HAS_ACCELERATE) && (PLUSS_HAS_ACCELERATE == 1)
// Contiguous float32/float64 input goes through the platform's vectorised math library, split over threads for large inputs.
template <class T, class Vv>
static bool vector_math_(const Series& a, Series& out, Vv&& vv) {
  if (!fast_contiguous_unary_ok_(a, out)) return false;
  const auto n = out.numel();
  if (n > static_cast<std::int64_t>(std::numeric_limits<int>::max())) return false;
  auto* op = reinterpret_cast<T*>(out.raw_data());
  const auto* ap = reinterpret_cast<const T*>(a.raw_data());
  for_each_chunk_(n, [&](std::int64_t b0, std::int64_t b1) {
    int nn = static_cast<int>(b1 - b0);
    vv(op + b0, ap + b0, &nn);
  });
  return true;
}
#define PLUSS_VV_(T, VV) if (vector_math_<T>(a, out, [](T* o, const T* i, const int* n) { VV(o, i, n); })) return;
#else
#define PLUSS_VV_(T, VV)
#endif

void affexp(const Series& a,Series& out,double scale,double bias) {
  const auto run=[&]<class T>(T) {
    const auto* input=reinterpret_cast<const T*>(a.raw_data());
    auto* output=reinterpret_cast<T*>(out.raw_data());
    const math_span::Affine<T> transform{T(scale),T(bias)};
    for_each_chunk_(a.numel(),[&](auto first,auto end) {
      math_span::apply_with_route<math_span::Op::exp>(
          input+first,output+first,end-first,transform);
    });
  };
  if (a.scalar_type()==ScalarType::Float32) run(float{});
  else run(double{});
}

template<math_span::Op operation, class T>
static bool apply_math(const Series& a, Series& out) {
  if (!fast_contiguous_unary_ok_(a,out) || a.numel()<8) return false;
  const auto* input=reinterpret_cast<const T*>(a.raw_data());
  auto* output=reinterpret_cast<T*>(out.raw_data());
  if constexpr (operation==math_span::Op::tanh && std::is_same_v<T,float>) {
    // One AVX-512 worker handles a cache-sized span without scheduling
    // overhead or contention between sibling hardware threads.
    constexpr std::int64_t serial_limit = 1LL << 17;
    if (a.numel()<=serial_limit &&
        dispatch::arithmetic().selected.route==dispatch::Route::Avx512) {
      math_span::apply<operation>(input,output,a.numel());
      return true;
    }
  }
  for_each_chunk_(a.numel(), [&](auto first,auto end) {
    math_span::apply<operation>(input+first,output+first,end-first);
  });
  return true;
}

// Decompose finite complex tiles into the same real spans as the public
// real operators. Keep scalar libm at branch cuts, poles and extreme scales.
template<class C, math_span::Op op, class Scalar>
static void complex_math(const Series& a, Series& out, Scalar fallback) {
  using T=typename C::value_type;
  using math_span::Op;
  if (!fast_contiguous_unary_ok_(a,out) || a.numel()<16 ||
      std::fegetround()!=FE_TONEAREST ||
      dispatch::arithmetic().selected.route==dispatch::Route::Baseline) {
    unary_apply<C>(a,out,fallback);
    return;
  }
  const auto* x=reinterpret_cast<const C*>(a.raw_data());
  auto* y=reinterpret_cast<C*>(out.raw_data());
  pluss::msharp::parallel_for(0,a.numel(),8192,[&](std::int64_t first,std::int64_t last) {
    constexpr int tile=256;
    alignas(64) T angle[tile], arg[tile], sine[tile], cosine[tile], e[tile], t[tile];
    bool regular[tile];
    for (auto base=first;base<last;base+=tile) {
      const int n=int(std::min<std::int64_t>(tile,last-base));
      for (int j=0;j<n;++j) {
        const C z=x[base+j];
        constexpr bool trig=op==Op::sin || op==Op::cos;
        T u=trig ? z.imag() : z.real();
        T v=trig ? z.real() : z.imag();
        bool ok=std::abs(u)<=20 && std::abs(v)<=20;
        if constexpr (op==Op::log) {
          // Avoid cancellation near the unit circle and retain atan2's
          // convention for the signed imaginary zero on the negative axis.
          const T norm=ok ? u*u+v*v : 0;
          ok=norm>=std::numeric_limits<T>::min() && (norm<.5 || norm>2);
          arg[j]=ok ? norm : T(1);
        } else {
          angle[j]=ok ? v : 0;
          arg[j]=ok ? u : 0;
        }
        regular[j]=ok;
      }
      if constexpr (op==Op::log) {
        math_span::apply<Op::log>(arg,e,n);
      } else {
        math_span::apply<Op::sin>(angle,sine,n);
        math_span::apply<Op::cos>(angle,cosine,n);
        math_span::apply<Op::exp>(arg,e,n);
        if constexpr (op!=Op::exp) math_span::apply<Op::tanh>(arg,t,n);
      }
      for (int j=0;j<n;++j) {
        const C z=x[base+j];
        if (!regular[j]) { y[base+j]=fallback(z); continue; }
        if constexpr (op==Op::log) {
          y[base+j]=C(T(.5)*e[j],std::atan2(z.imag(),z.real()));
        } else if constexpr (op==Op::exp) {
          y[base+j]=C(e[j]*cosine[j],e[j]*sine[j]);
        } else {
          // sinh(u) = tanh(u) cosh(u) avoids subtracting nearly equal exponentials.
          T ch=T(.5)*(e[j]+T(1)/e[j]), sh=t[j]*ch;
          if constexpr (op==Op::sin) y[base+j]=C(sine[j]*ch,cosine[j]*sh);
          if constexpr (op==Op::cos) y[base+j]=C(cosine[j]*ch,-sine[j]*sh);
          if constexpr (op==Op::tanh) {
            T den=sh*sh+cosine[j]*cosine[j];
            y[base+j]=den<T(.01) ? fallback(z) : C(sh*ch/den,sine[j]*cosine[j]/den);
          }
        }
      }
    }
  });
}

#define DEFINE_UNARY(name, VVD, VVF, EXPR_D, EXPR_F) \
  void name(const Series& a, Series& out) { \
    switch (a.scalar_type()) { \
      case ScalarType::Float64: \
        PLUSS_VV_(double, VVD) \
        if (apply_math<math_span::Op::name,double>(a,out)) return; \
        unary_apply<double>(a, out, [](double x) { return (EXPR_D); }); \
        return; \
      case ScalarType::Float32: \
        PLUSS_VV_(float, VVF) \
        if (apply_math<math_span::Op::name,float>(a,out)) return; \
        unary_apply<float>(a, out, [](float x) { return static_cast<float>(EXPR_F); }); \
        return; \
      case ScalarType::Float16: \
        if (narrow::unary<Float16,math_span::Op::name>(a,out)) return; \
        unary_apply_convert<Float16, Float16>( \
            a, out, \
            [](Float16 x) { return float16_to_float(x); }, \
            [](float y) { return float16_from_float(y); }, \
            [](float x) { return static_cast<float>(EXPR_F); }); \
        return; \
      case ScalarType::BFloat16: \
        if (narrow::unary<BFloat16,math_span::Op::name>(a,out)) return; \
        unary_apply_convert<BFloat16, BFloat16>( \
            a, out, \
            [](BFloat16 x) { return bfloat16_to_float(x); }, \
            [](float y) { return bfloat16_from_float(y); }, \
            [](float x) { return static_cast<float>(EXPR_F); }); \
        return; \
      case ScalarType::Float8E4M3FN: \
        unary_apply_convert<Float8E4M3FN, Float8E4M3FN>( \
            a, out, \
            [](Float8E4M3FN x) { return float8e4m3fn_to_float(x); }, \
            [](float y) { return float8e4m3fn_from_float(y); }, \
            [](float x) { return static_cast<float>(EXPR_F); }); \
        return; \
      case ScalarType::Float8E5M2: \
        unary_apply_convert<Float8E5M2, Float8E5M2>( \
            a, out, \
            [](Float8E5M2 x) { return float8e5m2_to_float(x); }, \
            [](float y) { return float8e5m2_from_float(y); }, \
            [](float x) { return static_cast<float>(EXPR_F); }); \
        return; \
      case ScalarType::Complex64: \
        complex_math<Complex64, math_span::Op::name>(a, out, [](Complex64 x) { return static_cast<Complex64>(EXPR_D); }); \
        return; \
      case ScalarType::Complex128: \
        complex_math<Complex128, math_span::Op::name>(a, out, [](Complex128 x) { return static_cast<Complex128>(EXPR_D); }); \
        return; \
      default: \
        break; \
    } \
    throw_error(#name ": dtype not implemented"); \
  }

DEFINE_UNARY(exp, vvexp, vvexpf, std::exp(x), std::exp(x))
DEFINE_UNARY(log, vvlog, vvlogf, std::log(x), std::log(x))
DEFINE_UNARY(sin, vvsin, vvsinf, std::sin(x), std::sin(x))
DEFINE_UNARY(cos, vvcos, vvcosf, std::cos(x), std::cos(x))
DEFINE_UNARY(tanh, vvtanh, vvtanhf, std::tanh(x), std::tanh(x))

#undef DEFINE_UNARY

} // namespace pluss::codem::native::cpu
