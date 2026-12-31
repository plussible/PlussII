#include "CodeM/core/Float8.h"
#include "NarrowMath.h"
#include "VectorMath.h"
#include "MSharp/Parallel.h"
#include "CodeM/native/cpu/UnaryBasicOps.h"
#include "CodeM/core/Complex.h"
#include "CodeM/core/Errors.h"
#include "CodeM/core/SeriesIterator.h"
#include "CodeM/core/Half.h"
#include <algorithm>
#include <cmath>
#include <cstdint>

namespace pluss::codem::native::cpu {

static bool fast_contiguous_unary_ok_(const Series& a, const Series& out) {
  if (!(a.is_contiguous() && out.is_contiguous() && a.numel() == out.numel())) return false;
  if (a.sizes().size() != out.sizes().size()) return false;
  return a.is_contiguous() && out.is_contiguous() &&
         std::equal(a.sizes().begin(), a.sizes().end(), out.sizes().begin());
}

template <class T, class Op>
static void fast_contiguous_unary_(const Series& a, Series& out, Op&& op) {
  const auto n = out.numel();
  const auto* ap = reinterpret_cast<const T*>(a.raw_data());
  auto* optr = reinterpret_cast<T*>(out.raw_data());
#if defined(__clang__)
#pragma clang loop vectorize(enable)
#pragma clang loop interleave(enable)
#endif
  for (std::int64_t i=0;i<n;++i) optr[i] = op(ap[i]);
}

template <class T, class Fn>
static void unary_loop(const Series& a, Series& out, Fn&& fn) {
  if (fast_contiguous_unary_ok_(a,out)) { fast_contiguous_unary_<T>(a,out,fn); return; }
  SeriesIterator it = SeriesIterator::unary(a,out);
  auto* op = reinterpret_cast<T*>(out.raw_data());
  const auto* ap = reinterpret_cast<const T*>(a.raw_data());
  it.for_each_index([&](std::int64_t lin, std::int64_t ao, std::int64_t, std::int64_t){
    op[lin] = fn(ap[ao]);
  });
}

template <class HalfT, class ToF32, class FromF32, class Fn>
static void unary_half_loop(const Series& a, Series& out, Fn&& fn, ToF32&& to, FromF32&& from) {
  SeriesIterator it = SeriesIterator::unary(a,out);
  auto* op = reinterpret_cast<HalfT*>(out.raw_data());
  const auto* ap = reinterpret_cast<const HalfT*>(a.raw_data());
  it.for_each_index([&](std::int64_t lin, std::int64_t ao, std::int64_t, std::int64_t){
    op[lin] = from(fn(to(ap[ao])));
  });
}

// round / floor / ceil / trunc are the identity on integral dtypes -- a whole
// number rounds to itself. The math kernels above only cover floats, so integer
// Series land here (out has the same dtype as the input). Returns true when it
// handled the copy.
static bool unary_integral_identity_(const Series& a, Series& out) {
  switch (a.scalar_type()) {
    case ScalarType::Bool: [[fallthrough]];
    case ScalarType::UInt8:  unary_loop<std::uint8_t>(a,out,[](std::uint8_t x){ return x; }); return true;
    case ScalarType::UInt16: unary_loop<std::uint16_t>(a,out,[](std::uint16_t x){ return x; }); return true;
    case ScalarType::UInt32: unary_loop<std::uint32_t>(a,out,[](std::uint32_t x){ return x; }); return true;
    case ScalarType::UInt64: unary_loop<std::uint64_t>(a,out,[](std::uint64_t x){ return x; }); return true;
    case ScalarType::Int8:   unary_loop<std::int8_t>(a,out,[](std::int8_t x){ return x; }); return true;
    case ScalarType::Int16:  unary_loop<std::int16_t>(a,out,[](std::int16_t x){ return x; }); return true;
    case ScalarType::Int32:  unary_loop<std::int32_t>(a,out,[](std::int32_t x){ return x; }); return true;
    case ScalarType::Int64:  unary_loop<std::int64_t>(a,out,[](std::int64_t x){ return x; }); return true;
    default: return false;
  }
}

template<class T>
static void sqrt_real(const Series& a, Series& out) {
  // Use hardware sqrt on Apple Silicon too. vvsqrtf exceeded the 1 ULP limit.
  if (fast_contiguous_unary_ok_(a,out) && a.numel()>=8) {
    const auto* src=reinterpret_cast<const T*>(a.raw_data());
    auto* dst=reinterpret_cast<T*>(out.raw_data());
    pluss::msharp::parallel_for(0,a.numel(),32768,[&](auto first,auto end) {
      math_span::apply<math_span::Op::sqrt>(src+first,dst+first,end-first);
    });
    return;
  }
  unary_loop<T>(a,out,[](T x){ return std::sqrt(x); });
}

// Form the larger component without cancellation. Recover the smaller
// from 2*u*v=imag(z). Keep libm for zeros, exceptional values and scales
// where directly squaring a component would lose the norm.
template<class C>
static void sqrt_complex(const Series& a,Series& out) {
  using T=typename C::value_type;
  if (!fast_contiguous_unary_ok_(a,out) || a.numel()<8 ||
      std::fegetround()!=FE_TONEAREST ||
      dispatch::arithmetic().selected.route==dispatch::Route::Baseline) {
    unary_loop<C>(a,out,[](C z){return std::sqrt(z);});
    return;
  }
  const auto* x=reinterpret_cast<const C*>(a.raw_data());
  auto* y=reinterpret_cast<C*>(out.raw_data());
  const T low=std::sqrt(std::numeric_limits<T>::min());
  const T high=std::sqrt(std::numeric_limits<T>::max())/2;
  pluss::msharp::parallel_for(0,a.numel(),8192,[&](std::int64_t first,std::int64_t last) {
    constexpr int tile=256;
    alignas(64) T norm[tile], real[tile];
    bool regular[tile];
    for (auto base=first;base<last;base+=tile) {
      int n=int(std::min<std::int64_t>(tile,last-base));
      for (int j=0;j<n;++j) {
        T r=std::abs(x[base+j].real()), i=std::abs(x[base+j].imag());
        regular[j]=r<=high && i<=high && (r>=low || i>=low);
        if (!regular[j]) { r=1; i=0; }
        real[j]=r;
        norm[j]=r*r+i*i;
      }
      math_span::apply<math_span::Op::sqrt>(norm,norm,n);
      for (int j=0;j<n;++j) norm[j]=(norm[j]+real[j])*T(.5);
      math_span::apply<math_span::Op::sqrt>(norm,norm,n);
      for (int j=0;j<n;++j) {
        C z=x[base+j];
        if (!regular[j]) { y[base+j]=std::sqrt(z); continue; }
        T u=norm[j], v=z.imag()/(2*u);
        y[base+j]=z.real()<0 ? C(std::abs(v),std::copysign(u,z.imag())) : C(u,v);
      }
    }
  });
}

void sqrt(const Series& a, Series& out) {
  switch (a.scalar_type()) {
    case ScalarType::Float64: sqrt_real<double>(a,out); return;
    case ScalarType::Float32: sqrt_real<float>(a,out); return;
    case ScalarType::Float16:
      if (narrow::unary<Float16,math_span::Op::sqrt>(a,out)) return;
      unary_half_loop<Float16>(a,out,[](float x){ return std::sqrt(x); }, float16_to_float, float16_from_float); return;
    case ScalarType::BFloat16:
      if (narrow::unary<BFloat16,math_span::Op::sqrt>(a,out)) return;
      unary_half_loop<BFloat16>(a,out,[](float x){ return std::sqrt(x); }, bfloat16_to_float, bfloat16_from_float); return;
    case ScalarType::Complex64: sqrt_complex<Complex64>(a,out); return;
    case ScalarType::Complex128: sqrt_complex<Complex128>(a,out); return;
    default: break;
  }
  throw_error("sqrt: dtype not implemented");
}

void floor(const Series& a, Series& out) {
  switch (a.scalar_type()) {
    case ScalarType::Float64: unary_loop<double>(a,out,[](double x){ return std::floor(x); }); return;
    case ScalarType::Float32: unary_loop<float>(a,out,[](float x){ return std::floor(x); }); return;
    case ScalarType::Float16: unary_half_loop<Float16>(a,out,[](float x){ return std::floor(x); }, float16_to_float, float16_from_float); return;
    case ScalarType::Float8E4M3FN: unary_half_loop<Float8E4M3FN>(a,out,[](float x){ return std::floor(x); }, float8e4m3fn_to_float, float8e4m3fn_from_float); return;
    case ScalarType::Float8E5M2: unary_half_loop<Float8E5M2>(a,out,[](float x){ return std::floor(x); }, float8e5m2_to_float, float8e5m2_from_float); return;
    case ScalarType::BFloat16: unary_half_loop<BFloat16>(a,out,[](float x){ return std::floor(x); }, bfloat16_to_float, bfloat16_from_float); return;
    default: break;
  }
  if (unary_integral_identity_(a, out)) return;
  throw_error("floor: dtype not implemented");
}

void ceil(const Series& a, Series& out) {
  switch (a.scalar_type()) {
    case ScalarType::Float64: unary_loop<double>(a,out,[](double x){ return std::ceil(x); }); return;
    case ScalarType::Float32: unary_loop<float>(a,out,[](float x){ return std::ceil(x); }); return;
    case ScalarType::Float16: unary_half_loop<Float16>(a,out,[](float x){ return std::ceil(x); }, float16_to_float, float16_from_float); return;
    case ScalarType::Float8E4M3FN: unary_half_loop<Float8E4M3FN>(a,out,[](float x){ return std::ceil(x); }, float8e4m3fn_to_float, float8e4m3fn_from_float); return;
    case ScalarType::Float8E5M2: unary_half_loop<Float8E5M2>(a,out,[](float x){ return std::ceil(x); }, float8e5m2_to_float, float8e5m2_from_float); return;
    case ScalarType::BFloat16: unary_half_loop<BFloat16>(a,out,[](float x){ return std::ceil(x); }, bfloat16_to_float, bfloat16_from_float); return;
    default: break;
  }
  if (unary_integral_identity_(a, out)) return;
  throw_error("ceil: dtype not implemented");
}

void round(const Series& a, Series& out) {
  switch (a.scalar_type()) {
    case ScalarType::Float64: unary_loop<double>(a,out,[](double x){ return std::nearbyint(x); }); return;
    case ScalarType::Float32: unary_loop<float>(a,out,[](float x){ return std::nearbyint(x); }); return;
    case ScalarType::Float16: unary_half_loop<Float16>(a,out,[](float x){ return std::nearbyint(x); }, float16_to_float, float16_from_float); return;
    case ScalarType::Float8E4M3FN: unary_half_loop<Float8E4M3FN>(a,out,[](float x){ return std::nearbyint(x); }, float8e4m3fn_to_float, float8e4m3fn_from_float); return;
    case ScalarType::Float8E5M2: unary_half_loop<Float8E5M2>(a,out,[](float x){ return std::nearbyint(x); }, float8e5m2_to_float, float8e5m2_from_float); return;
    case ScalarType::BFloat16: unary_half_loop<BFloat16>(a,out,[](float x){ return std::nearbyint(x); }, bfloat16_to_float, bfloat16_from_float); return;
    default: break;
  }
  if (unary_integral_identity_(a, out)) return;
  throw_error("round: dtype not implemented");
}

void trunc(const Series& a, Series& out) {
  switch (a.scalar_type()) {
    case ScalarType::Float64: unary_loop<double>(a,out,[](double x){ return std::trunc(x); }); return;
    case ScalarType::Float32: unary_loop<float>(a,out,[](float x){ return std::trunc(x); }); return;
    case ScalarType::Float16: unary_half_loop<Float16>(a,out,[](float x){ return std::trunc(x); }, float16_to_float, float16_from_float); return;
    case ScalarType::Float8E4M3FN: unary_half_loop<Float8E4M3FN>(a,out,[](float x){ return std::trunc(x); }, float8e4m3fn_to_float, float8e4m3fn_from_float); return;
    case ScalarType::Float8E5M2: unary_half_loop<Float8E5M2>(a,out,[](float x){ return std::trunc(x); }, float8e5m2_to_float, float8e5m2_from_float); return;
    case ScalarType::BFloat16: unary_half_loop<BFloat16>(a,out,[](float x){ return std::trunc(x); }, bfloat16_to_float, bfloat16_from_float); return;
    default: break;
  }
  if (unary_integral_identity_(a, out)) return;
  throw_error("trunc: dtype not implemented");
}

void isnan(const Series& a, Series& out) {
  PLUSS_CHECK(out.scalar_type()==ScalarType::Bool, "isnan: out must be Bool");
  SeriesIterator it = SeriesIterator::unary(a,out);
  auto* op = reinterpret_cast<std::uint8_t*>(out.raw_data());
  switch (a.scalar_type()) {
    case ScalarType::Float64: {
      const auto* ap = reinterpret_cast<const double*>(a.raw_data());
      it.for_each_index([&](std::int64_t lin, std::int64_t ao, std::int64_t, std::int64_t){ op[lin] = std::isnan(ap[ao]) ? 1 : 0; });
      return;
    }
    case ScalarType::Float32: {
      const auto* ap = reinterpret_cast<const float*>(a.raw_data());
      it.for_each_index([&](std::int64_t lin, std::int64_t ao, std::int64_t, std::int64_t){ op[lin] = std::isnan(ap[ao]) ? 1 : 0; });
      return;
    }
    case ScalarType::Float16: {
      const auto* ap = reinterpret_cast<const Float16*>(a.raw_data());
      it.for_each_index([&](std::int64_t lin, std::int64_t ao, std::int64_t, std::int64_t){ op[lin] = std::isnan(float16_to_float(ap[ao])) ? 1 : 0; });
      return;
    }
    case ScalarType::BFloat16: {
      const auto* ap = reinterpret_cast<const BFloat16*>(a.raw_data());
      it.for_each_index([&](std::int64_t lin, std::int64_t ao, std::int64_t, std::int64_t){ op[lin] = std::isnan(bfloat16_to_float(ap[ao])) ? 1 : 0; });
      return;
    }
    default: break;
  }
  // ints => always false
  it.for_each_index([&](std::int64_t lin, std::int64_t, std::int64_t, std::int64_t){ op[lin] = 0; });
}

void isinf(const Series& a, Series& out) {
  PLUSS_CHECK(out.scalar_type()==ScalarType::Bool, "isinf: out must be Bool");
  SeriesIterator it = SeriesIterator::unary(a,out);
  auto* op = reinterpret_cast<std::uint8_t*>(out.raw_data());
  switch (a.scalar_type()) {
    case ScalarType::Float64: {
      const auto* ap = reinterpret_cast<const double*>(a.raw_data());
      it.for_each_index([&](std::int64_t lin, std::int64_t ao, std::int64_t, std::int64_t){ op[lin] = std::isinf(ap[ao]) ? 1 : 0; });
      return;
    }
    case ScalarType::Float32: {
      const auto* ap = reinterpret_cast<const float*>(a.raw_data());
      it.for_each_index([&](std::int64_t lin, std::int64_t ao, std::int64_t, std::int64_t){ op[lin] = std::isinf(ap[ao]) ? 1 : 0; });
      return;
    }
    case ScalarType::Float16: {
      const auto* ap = reinterpret_cast<const Float16*>(a.raw_data());
      it.for_each_index([&](std::int64_t lin, std::int64_t ao, std::int64_t, std::int64_t){ op[lin] = std::isinf(float16_to_float(ap[ao])) ? 1 : 0; });
      return;
    }
    case ScalarType::BFloat16: {
      const auto* ap = reinterpret_cast<const BFloat16*>(a.raw_data());
      it.for_each_index([&](std::int64_t lin, std::int64_t ao, std::int64_t, std::int64_t){ op[lin] = std::isinf(bfloat16_to_float(ap[ao])) ? 1 : 0; });
      return;
    }
    default: break;
  }
  it.for_each_index([&](std::int64_t lin, std::int64_t, std::int64_t, std::int64_t){ op[lin] = 0; });
}

} // namespace pluss::codem::native::cpu
