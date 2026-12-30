#include "TypedAdd.h"
#include "CodeM/core/Float8.h"
#include "CodeM/native/cpu/ScalarSpan.h"
#include "CodeM/core/Errors.h"
#include "CodeM/core/Half.h"
#include "CodeM/core/Complex.h"
#include "CodeM/core/ScalarType.h"
#include "CodeM/core/SeriesSlim.h"
#include "CodeM/core/SeriesIterator.h"
#include "CodeM/native/cpu/ElementwiseOps.h"
#include "CodeM/native/cpu/TernaryApply.h"
#include "MSharp/Parallel.h"

#include <cmath>
#include <cstdint>
#include <algorithm>
#include <sstream>
#include <type_traits>
#include "CodeM/native/cpu/CpuDispatch.h"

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

static bool fast_contiguous_binary_ok_(const Series& a, const Series& b, const Series& out) {
  const bool same_ab = a.sizes().size() == b.sizes().size() &&
                       std::equal(a.sizes().begin(), a.sizes().end(), b.sizes().begin());
  const bool same_ao = a.sizes().size() == out.sizes().size() &&
                       std::equal(a.sizes().begin(), a.sizes().end(), out.sizes().begin());
  return a.is_contiguous() && b.is_contiguous() && out.is_contiguous() &&
         a.numel() == b.numel() && a.numel() == out.numel() &&
         same_ab && same_ao;
}

template <class T, class Op>
static void fast_contiguous_binary_(const Series& a, const Series& b, Series& out, Op&& op) {
  const auto n = out.numel();
  const auto* ap = reinterpret_cast<const T*>(a.raw_data());
  const auto* bp = reinterpret_cast<const T*>(b.raw_data());
  auto* optr = reinterpret_cast<T*>(out.raw_data());
  for_each_chunk_(n, [&](std::int64_t b0, std::int64_t b1) {
#if defined(__clang__)
#pragma clang loop vectorize(enable)
#pragma clang loop interleave(enable)
#endif
    for (std::int64_t i = b0; i < b1; ++i) optr[i] = op(ap[i], bp[i]);
  });
}

// Resolve the operation before MSharp partitions the span.
template <class T>
static void run_span(const Series& a, const Series& b, Series& out,
                     dispatch::Binary<T> fn, dispatch::Route route) {
  const auto n = out.numel();
  if (n == 0) return;
  const auto* x = reinterpret_cast<const T*>(a.raw_data());
  const auto* y = reinterpret_cast<const T*>(b.raw_data());
  auto* z = reinterpret_cast<T*>(out.raw_data());
  if (n < (1LL << 20)) {
    fn(x, y, z, n);
    return;
  }
  // A 1 MiB minimum per input gives FP64 twice as many blocks as the
  // previous fixed element count on Apple Silicon. Keep portable defaults.
  const std::int64_t minimum = route == dispatch::Route::Accelerate
      ? (1LL << 20) / sizeof(T) : (1LL << 17);
  // On two-worker Arm machines larger spans limit contention on the queue.
  const bool small_arm = route == dispatch::Route::Neon && pluss::msharp::cpu_budget().workers() <= 2;
  const auto grain = std::max<std::int64_t>(small_arm ? 1LL << 18 : minimum, n / 32);
  pluss::msharp::parallel_for(0, n, grain, [&](std::int64_t first, std::int64_t end) {
    fn(x + first, y + first, z + first, end - first);
  });
}

template <class T, class Op>
static void binary_apply(const Series& a, const Series& b, Series& out, Op&& op, dispatch::Binary<T> span = nullptr) {
  if (!span && fast_contiguous_binary_ok_(a,b,out)) { fast_contiguous_binary_<T>(a,b,out,op); return; }
  SeriesIterator it = SeriesIterator::binary(a, b, out);
  const auto* ap = reinterpret_cast<const T*>(a.raw_data());
  const auto* bp = reinterpret_cast<const T*>(b.raw_data());
  auto* optr = reinterpret_cast<T*>(out.raw_data());
  it.for_each_run([&](std::int64_t lin, std::int64_t ao, std::int64_t bo, std::int64_t n, std::int64_t sa,
                      std::int64_t sb) {
    T* to = optr + lin;
    const T* x = ap + ao;
    const T* y = bp + bo;
    // The usual shapes (both running, or one of them held) get loops the compiler can vectorise.
    if (sa == 1 && sb == 1) {
      if (span && n >= 32) return span(x,y,to,n);
      for (std::int64_t i = 0; i < n; ++i) to[i] = op(x[i], y[i]);
    } else if (sa == 1 && sb == 0) {
      const T held = *y;
      for (std::int64_t i = 0; i < n; ++i) to[i] = op(x[i], held);
    } else if (sa == 0 && sb == 1) {
      const T held = *x;
      for (std::int64_t i = 0; i < n; ++i) to[i] = op(held, y[i]);
    } else {
      for (std::int64_t i = 0; i < n; ++i) to[i] = op(x[i * sa], y[i * sb]);
    }
  });
}



// One dispatch per expression, including row broadcasts. The iterator
// handles outer strides and supplies contiguous runs without expanding rows.
template<class T, class Op>
static void arithmetic_apply(const Series& a, const Series& b, Series& out,
                             dispatch::Binary<T> dispatch::SpanOps<T>::*member, Op op) {
  const auto& table = dispatch::arithmetic();
  const auto& ops = [&]() -> const dispatch::SpanOps<T>& {
    if constexpr (std::is_same_v<T,float>) return table.f32;
    else return table.f64;
  }();
  auto fn = ops.*member;
  if (fast_contiguous_binary_ok_(a,b,out))
    return run_span(a,b,out,fn,table.selected.route);
  // Hold a scalar once for the whole flattened input. No per-row
  // iterator state, expanded buffer or change to operand order.
  if (out.numel() == 0) return;
  if (a.numel() == 1 || b.numel() == 1) {
    const bool left = a.numel() == 1;
    const auto& dense = left ? b : a;
    if (dense.is_contiguous() && out.is_contiguous() && dense.numel() == out.numel()) {
      const T value = *reinterpret_cast<const T*>((left ? a : b).raw_data());
      auto* dst = reinterpret_cast<T*>(out.raw_data());
      const auto* src = reinterpret_cast<const T*>(dense.raw_data());
      scalar_span(src, dst, out.numel(), value, left, op);
      return;
    }
  }
  binary_apply<T>(a,b,out,op,fn);
}

template <class T, class Op>
static void unary_apply(const Series& a, Series& out, Op&& op) {
  SeriesIterator it = SeriesIterator::unary(a, out);
  const auto* ap = reinterpret_cast<const T*>(a.raw_data());
  auto* optr = reinterpret_cast<T*>(out.raw_data());
  it.for_each_run([&](std::int64_t lin, std::int64_t ao, std::int64_t, std::int64_t n, std::int64_t sa, std::int64_t) {
    T* to = optr + lin;
    const T* x = ap + ao;
    if (sa == 1) {
      for (std::int64_t i = 0; i < n; ++i) to[i] = op(x[i]);
    } else {
      for (std::int64_t i = 0; i < n; ++i) to[i] = op(x[i * sa]);
    }
  });
}

// Float16/BFloat16: compute in float32 then cast back to storage type.
template <class HalfT, class FromF32, class ToF32, class Op>
static void binary_half_apply(const Series& a, const Series& b, Series& out, Op&& op, FromF32&& from, ToF32&& to) {
  if (fast_contiguous_binary_ok_(a,b,out)) {
    fast_contiguous_binary_<HalfT>(a,b,out,[&](HalfT x,HalfT y){return from(op(to(x),to(y)));});
    return;
  }
  SeriesIterator it = SeriesIterator::binary(a, b, out);
  const auto* ap = reinterpret_cast<const HalfT*>(a.raw_data());
  const auto* bp = reinterpret_cast<const HalfT*>(b.raw_data());
  auto* optr = reinterpret_cast<HalfT*>(out.raw_data());
  it.for_each_index([&](std::int64_t lin, std::int64_t ao, std::int64_t bo, std::int64_t){
    const float x = to(ap[ao]);
    const float y = to(bp[bo]);
    optr[lin] = from(op(x,y));
  });
}

template <class HalfT, class FromF32, class ToF32, class Op>
static void unary_half_apply(const Series& a, Series& out, Op&& op, FromF32&& from, ToF32&& to) {
  SeriesIterator it = SeriesIterator::unary(a, out);
  const auto* ap = reinterpret_cast<const HalfT*>(a.raw_data());
  auto* optr = reinterpret_cast<HalfT*>(out.raw_data());
  it.for_each_index([&](std::int64_t lin, std::int64_t ao, std::int64_t, std::int64_t){
    const float x = to(ap[ao]);
    optr[lin] = from(op(x));
  });
}

#define DISPATCH_BINARY_INTS(name, OP) \
  void name(const Series& a, const Series& b, const Series& out_) { \
    auto& out = const_cast<Series&>(out_); \
    switch (a.scalar_type()) { \
      case ScalarType::Float64: arithmetic_apply<double>(a,b,out,&dispatch::SpanOps<double>::name,[](double x,double y){ return (double)(x OP y); }); return; \
      case ScalarType::Float32: arithmetic_apply<float>(a,b,out,&dispatch::SpanOps<float>::name,[](float x,float y){ return (float)(x OP y); }); return; \
      case ScalarType::Float8E4M3FN: binary_half_apply<Float8E4M3FN>(a,b,out,[](float x,float y){ return (float)(x OP y); }, float8e4m3fn_from_float, float8e4m3fn_to_float); return; \
      case ScalarType::Float8E5M2: binary_half_apply<Float8E5M2>(a,b,out,[](float x,float y){ return (float)(x OP y); }, float8e5m2_from_float, float8e5m2_to_float); return; \
      case ScalarType::Float16: binary_half_apply<Float16>(a,b,out,[](float x,float y){ return (float)(x OP y); }, float16_from_float, float16_to_float); return; \
      case ScalarType::BFloat16: binary_half_apply<BFloat16>(a,b,out,[](float x,float y){ return (float)(x OP y); }, bfloat16_from_float, bfloat16_to_float); return; \
      case ScalarType::Complex64: binary_apply<Complex64>(a,b,out,[](Complex64 x, Complex64 y){ return x OP y; }); return; \
      case ScalarType::Complex128: binary_apply<Complex128>(a,b,out,[](Complex128 x, Complex128 y){ return x OP y; }); return; \
      case ScalarType::Int8: binary_apply<std::int8_t>(a,b,out,[](auto x,auto y){ return (std::int8_t)(x OP y); }); return; \
      case ScalarType::UInt8: binary_apply<std::uint8_t>(a,b,out,[](auto x,auto y){ return (std::uint8_t)(x OP y); }); return; \
      case ScalarType::Int16: binary_apply<std::int16_t>(a,b,out,[](auto x,auto y){ return (std::int16_t)(x OP y); }); return; \
      case ScalarType::UInt16: binary_apply<std::uint16_t>(a,b,out,[](auto x,auto y){ return (std::uint16_t)(x OP y); }); return; \
      case ScalarType::Int32: binary_apply<std::int32_t>(a,b,out,[](auto x,auto y){ return (std::int32_t)(x OP y); }); return; \
      case ScalarType::UInt32: binary_apply<std::uint32_t>(a,b,out,[](auto x,auto y){ return (std::uint32_t)(x OP y); }); return; \
      case ScalarType::Int64: binary_apply<std::int64_t>(a,b,out,[](auto x,auto y){ return (std::int64_t)(x OP y); }); return; \
      case ScalarType::UInt64: binary_apply<std::uint64_t>(a,b,out,[](auto x,auto y){ return (std::uint64_t)(x OP y); }); return; \
      default: throw_error(#name ": dtype not implemented"); \
    } \
  }

DISPATCH_BINARY_INTS(sub, -)
DISPATCH_BINARY_INTS(div, /)

#undef DISPATCH_BINARY_INTS

template<class T,bool mask=false>
static void typed_dense_(const Series& a,const Series& b,Series& out) {
  const auto* x=reinterpret_cast<const T*>(a.raw_data());
  const auto* y=reinterpret_cast<const T*>(b.raw_data());
  auto* z=reinterpret_cast<T*>(out.raw_data());
  auto fn=typed::select<T,mask>();
  for_each_chunk_(out.numel(),[&](auto begin,auto end) {
    if (end>begin) fn(x+begin,y+begin,z+begin,end-begin);
  });
}

void add(const Series& a, const Series& b, const Series& out_) {
  auto& out = const_cast<Series&>(out_);
  if (a.scalar_type()!=ScalarType::Float32 && a.scalar_type()!=ScalarType::Float64 &&
      fast_contiguous_binary_ok_(a,b,out)) {
    switch (a.scalar_type()) {
      case ScalarType::Float8E4M3FN: return typed_dense_<Float8E4M3FN>(a,b,out);
      case ScalarType::Float8E5M2: return typed_dense_<Float8E5M2>(a,b,out);
      case ScalarType::Float16: return typed_dense_<Float16>(a,b,out);
      case ScalarType::BFloat16: return typed_dense_<BFloat16>(a,b,out);
      case ScalarType::Complex64: return typed_dense_<Complex64>(a,b,out);
      case ScalarType::Complex128: return typed_dense_<Complex128>(a,b,out);
      case ScalarType::Int8: return typed_dense_<std::int8_t>(a,b,out);
      case ScalarType::UInt8: return typed_dense_<std::uint8_t>(a,b,out);
      case ScalarType::Int16: return typed_dense_<std::int16_t>(a,b,out);
      case ScalarType::UInt16: return typed_dense_<std::uint16_t>(a,b,out);
      case ScalarType::Int32: return typed_dense_<std::int32_t>(a,b,out);
      case ScalarType::UInt32: return typed_dense_<std::uint32_t>(a,b,out);
      case ScalarType::Int64: return typed_dense_<std::int64_t>(a,b,out);
      case ScalarType::UInt64: return typed_dense_<std::uint64_t>(a,b,out);
      default: break;
    }
  }
  switch (a.scalar_type()) {
    case ScalarType::Float64: arithmetic_apply<double>(a,b,out,&dispatch::SpanOps<double>::add,[](double x,double y){ return x + y; }); return;
    case ScalarType::Float32: arithmetic_apply<float>(a,b,out,&dispatch::SpanOps<float>::add,[](float x,float y){ return x + y; }); return;
    case ScalarType::Float8E4M3FN: binary_half_apply<Float8E4M3FN>(a,b,out,[](float x,float y){ return x + y; }, float8e4m3fn_from_float, float8e4m3fn_to_float); return;
    case ScalarType::Float8E5M2: binary_half_apply<Float8E5M2>(a,b,out,[](float x,float y){ return x + y; }, float8e5m2_from_float, float8e5m2_to_float); return;
    case ScalarType::Float16: binary_half_apply<Float16>(a,b,out,[](float x,float y){ return x + y; }, float16_from_float, float16_to_float); return;
    case ScalarType::BFloat16: binary_half_apply<BFloat16>(a,b,out,[](float x,float y){ return x + y; }, bfloat16_from_float, bfloat16_to_float); return;
    case ScalarType::Complex64: binary_apply<Complex64>(a,b,out,[](Complex64 x, Complex64 y){ return x + y; }); return;
    case ScalarType::Complex128: binary_apply<Complex128>(a,b,out,[](Complex128 x, Complex128 y){ return x + y; }); return;
    case ScalarType::Int8: binary_apply<std::int8_t>(a,b,out,[](auto x,auto y){ return (std::int8_t)(x + y); }); return;
    case ScalarType::UInt8: binary_apply<std::uint8_t>(a,b,out,[](auto x,auto y){ return (std::uint8_t)(x + y); }); return;
    case ScalarType::Int16: binary_apply<std::int16_t>(a,b,out,[](auto x,auto y){ return (std::int16_t)(x + y); }); return;
    case ScalarType::UInt16: binary_apply<std::uint16_t>(a,b,out,[](auto x,auto y){ return (std::uint16_t)(x + y); }); return;
    case ScalarType::Int32: binary_apply<std::int32_t>(a,b,out,[](auto x,auto y){ return (std::int32_t)(x + y); }); return;
    case ScalarType::UInt32: binary_apply<std::uint32_t>(a,b,out,[](auto x,auto y){ return (std::uint32_t)(x + y); }); return;
    case ScalarType::Int64: binary_apply<std::int64_t>(a,b,out,[](auto x,auto y){ return (std::int64_t)(x + y); }); return;
    case ScalarType::UInt64: binary_apply<std::uint64_t>(a,b,out,[](auto x,auto y){ return (std::uint64_t)(x + y); }); return;
    default: throw_error("add: dtype not implemented");
  }
}

void mul(const Series& a, const Series& b, const Series& out_) {
  auto& out = const_cast<Series&>(out_);
  switch (a.scalar_type()) {
    case ScalarType::Bool:
      if (fast_contiguous_binary_ok_(a,b,out)) return typed_dense_<std::uint8_t,true>(a,b,out);
      binary_apply<std::uint8_t>(a, b, out, [](std::uint8_t x, std::uint8_t y) {
        return static_cast<std::uint8_t>((x != 0) && (y != 0));
      });
      return;
    case ScalarType::Float64: arithmetic_apply<double>(a,b,out,&dispatch::SpanOps<double>::mul,[](double x,double y){ return x * y; }); return;
    case ScalarType::Float32: arithmetic_apply<float>(a,b,out,&dispatch::SpanOps<float>::mul,[](float x,float y){ return x * y; }); return;
    case ScalarType::Float8E4M3FN: binary_half_apply<Float8E4M3FN>(a,b,out,[](float x,float y){ return x * y; }, float8e4m3fn_from_float, float8e4m3fn_to_float); return;
    case ScalarType::Float8E5M2: binary_half_apply<Float8E5M2>(a,b,out,[](float x,float y){ return x * y; }, float8e5m2_from_float, float8e5m2_to_float); return;
    case ScalarType::Float16: binary_half_apply<Float16>(a,b,out,[](float x,float y){ return x * y; }, float16_from_float, float16_to_float); return;
    case ScalarType::BFloat16: binary_half_apply<BFloat16>(a,b,out,[](float x,float y){ return x * y; }, bfloat16_from_float, bfloat16_to_float); return;
    case ScalarType::Complex64: binary_apply<Complex64>(a,b,out,[](Complex64 x, Complex64 y){ return x * y; }); return;
    case ScalarType::Complex128: binary_apply<Complex128>(a,b,out,[](Complex128 x, Complex128 y){ return x * y; }); return;
    case ScalarType::Int8: binary_apply<std::int8_t>(a,b,out,[](auto x,auto y){ return (std::int8_t)(x * y); }); return;
    case ScalarType::UInt8: binary_apply<std::uint8_t>(a,b,out,[](auto x,auto y){ return (std::uint8_t)(x * y); }); return;
    case ScalarType::Int16: binary_apply<std::int16_t>(a,b,out,[](auto x,auto y){ return (std::int16_t)(x * y); }); return;
    case ScalarType::UInt16: binary_apply<std::uint16_t>(a,b,out,[](auto x,auto y){ return (std::uint16_t)(x * y); }); return;
    case ScalarType::Int32: binary_apply<std::int32_t>(a,b,out,[](auto x,auto y){ return (std::int32_t)(x * y); }); return;
    case ScalarType::UInt32: binary_apply<std::uint32_t>(a,b,out,[](auto x,auto y){ return (std::uint32_t)(x * y); }); return;
    case ScalarType::Int64: binary_apply<std::int64_t>(a,b,out,[](auto x,auto y){ return (std::int64_t)(x * y); }); return;
    case ScalarType::UInt64: binary_apply<std::uint64_t>(a,b,out,[](auto x,auto y){ return (std::uint64_t)(x * y); }); return;
    default: {
      std::ostringstream oss;
      oss << "mul: dtype not implemented (lhs=" << dtype_of(a.scalar_type()).name
          << ", rhs=" << dtype_of(b.scalar_type()).name
          << ", out=" << dtype_of(out.scalar_type()).name
          << ").";
      throw_error(oss.str());
    }
  }
}

// Integer-exact scalar op: unlike the double-based scalar convenience path in
// OpsInternal.cpp (ops_internal::add/sub/mul/div(a, double s), which round-trips
// the scalar through double and loses precision above 2^53), the scalar here
// stays a native std::int64_t and is cast down to T without ever touching a
// floating-point type -- correct for the full int64_t range. Contiguous same-
// shape in/out get the same vectorizable __restrict loop as fast_contiguous_binary_;
// anything else (broadcast views, non-contiguous strides) falls back to SeriesIterator.
template <class T, class Op>
static void scalar_apply_i64_(const Series& a, Series& out, std::int64_t s, Op&& op) {
  const T sv = static_cast<T>(s);
  const auto* ap = reinterpret_cast<const T*>(a.raw_data());
  auto* optr = reinterpret_cast<T*>(out.raw_data());
  if (a.is_contiguous() && out.is_contiguous() && a.numel() == out.numel()) {
    const auto n = out.numel();
    for_each_chunk_(n, [&](std::int64_t b0, std::int64_t b1) {
#if defined(__clang__)
#pragma clang loop vectorize(enable)
#pragma clang loop interleave(enable)
#endif
      for (std::int64_t i = b0; i < b1; ++i) optr[i] = op(ap[i], sv);
    });
    return;
  }
  SeriesIterator it = SeriesIterator::unary(a, out);
  it.for_each_index([&](std::int64_t lin, std::int64_t ao, std::int64_t, std::int64_t) {
    optr[lin] = op(ap[ao], sv);
  });
}

#define DISPATCH_SCALAR_I64(name, OP) \
  void name(const Series& a, std::int64_t s, const Series& out_) { \
    auto& out = const_cast<Series&>(out_); \
    switch (a.scalar_type()) { \
      case ScalarType::Int8: scalar_apply_i64_<std::int8_t>(a,out,s,[](auto x,auto y){ return (std::int8_t)(x OP y); }); return; \
      case ScalarType::UInt8: scalar_apply_i64_<std::uint8_t>(a,out,s,[](auto x,auto y){ return (std::uint8_t)(x OP y); }); return; \
      case ScalarType::Int16: scalar_apply_i64_<std::int16_t>(a,out,s,[](auto x,auto y){ return (std::int16_t)(x OP y); }); return; \
      case ScalarType::UInt16: scalar_apply_i64_<std::uint16_t>(a,out,s,[](auto x,auto y){ return (std::uint16_t)(x OP y); }); return; \
      case ScalarType::Int32: scalar_apply_i64_<std::int32_t>(a,out,s,[](auto x,auto y){ return (std::int32_t)(x OP y); }); return; \
      case ScalarType::UInt32: scalar_apply_i64_<std::uint32_t>(a,out,s,[](auto x,auto y){ return (std::uint32_t)(x OP y); }); return; \
      case ScalarType::Int64: scalar_apply_i64_<std::int64_t>(a,out,s,[](auto x,auto y){ return (std::int64_t)(x OP y); }); return; \
      case ScalarType::UInt64: scalar_apply_i64_<std::uint64_t>(a,out,s,[](auto x,auto y){ return (std::uint64_t)(x OP y); }); return; \
      default: throw_error(#name ": dtype must be integral"); \
    } \
  }

DISPATCH_SCALAR_I64(add_i64, +)
DISPATCH_SCALAR_I64(sub_i64, -)
DISPATCH_SCALAR_I64(mul_i64, *)
DISPATCH_SCALAR_I64(div_i64, /)
DISPATCH_SCALAR_I64(mod_i64, %)

#undef DISPATCH_SCALAR_I64

void neg(const Series& a, Series& out) {
  switch (a.scalar_type()) {
    case ScalarType::Float64: unary_apply<double>(a, out, [](double x) { return -x; }); return;
    case ScalarType::Float32: unary_apply<float>(a, out, [](float x) { return -x; }); return;
    case ScalarType::Float16:
      unary_half_apply<Float16>(a, out, [](float x) { return -x; }, float16_from_float, float16_to_float);
      return;
    case ScalarType::BFloat16:
      unary_half_apply<BFloat16>(a, out, [](float x) { return -x; }, bfloat16_from_float, bfloat16_to_float);
      return;
    case ScalarType::Complex64: unary_apply<Complex64>(a, out, [](Complex64 x) { return -x; }); return;
    case ScalarType::Complex128: unary_apply<Complex128>(a, out, [](Complex128 x) { return -x; }); return;
    case ScalarType::Int8: unary_apply<std::int8_t>(a, out, [](std::int8_t x) { return (std::int8_t)(-x); }); return;
    case ScalarType::UInt8: unary_apply<std::uint8_t>(a, out, [](std::uint8_t x) { return (std::uint8_t)(-x); }); return;
    case ScalarType::Int16: unary_apply<std::int16_t>(a, out, [](std::int16_t x) { return (std::int16_t)(-x); }); return;
    case ScalarType::UInt16: unary_apply<std::uint16_t>(a, out, [](std::uint16_t x) { return (std::uint16_t)(-x); }); return;
    case ScalarType::Int32: unary_apply<std::int32_t>(a, out, [](std::int32_t x) { return -x; }); return;
    case ScalarType::UInt32: unary_apply<std::uint32_t>(a, out, [](std::uint32_t x) { return (std::uint32_t)(-x); }); return;
    case ScalarType::Int64: unary_apply<std::int64_t>(a, out, [](std::int64_t x) { return -x; }); return;
    case ScalarType::UInt64: unary_apply<std::uint64_t>(a, out, [](std::uint64_t x) { return (std::uint64_t)(-x); }); return;
    default: throw_error("neg: dtype not implemented");
  }
}

void pow(const Series& a, const Series& b, const Series& out_) {
  auto& out = const_cast<Series&>(out_);
  auto ipow_u64 = [](std::uint64_t base, std::uint64_t exp) -> std::uint64_t {
    std::uint64_t acc = 1;
    while (exp > 0) {
      if ((exp & 1ULL) != 0ULL) acc *= base;
      exp >>= 1ULL;
      if (exp > 0) base *= base;
    }
    return acc;
  };
  switch (a.scalar_type()) {
    case ScalarType::Float64: binary_apply<double>(a,b,out,[](double x,double y){ return std::pow(x,y); }); return;
    case ScalarType::Float32: binary_apply<float>(a,b,out,[](float x,float y){ return std::pow(x,y); }); return;
    case ScalarType::Float16: binary_half_apply<Float16>(a,b,out,[](float x,float y){ return std::pow(x,y); }, float16_from_float, float16_to_float); return;
    case ScalarType::BFloat16: binary_half_apply<BFloat16>(a,b,out,[](float x,float y){ return std::pow(x,y); }, bfloat16_from_float, bfloat16_to_float); return;
    case ScalarType::Complex64: binary_apply<Complex64>(a,b,out,[](Complex64 x, Complex64 y){ return std::pow(x,y); }); return;
    case ScalarType::Complex128: binary_apply<Complex128>(a,b,out,[](Complex128 x, Complex128 y){ return std::pow(x,y); }); return;
    case ScalarType::UInt8:
      binary_apply<std::uint8_t>(a, b, out, [&](std::uint8_t x, std::uint8_t y) {
        return static_cast<std::uint8_t>(ipow_u64(static_cast<std::uint64_t>(x), static_cast<std::uint64_t>(y)));
      });
      return;
    case ScalarType::UInt16:
      binary_apply<std::uint16_t>(a, b, out, [&](std::uint16_t x, std::uint16_t y) {
        return static_cast<std::uint16_t>(ipow_u64(static_cast<std::uint64_t>(x), static_cast<std::uint64_t>(y)));
      });
      return;
    case ScalarType::UInt32:
      binary_apply<std::uint32_t>(a, b, out, [&](std::uint32_t x, std::uint32_t y) {
        return static_cast<std::uint32_t>(ipow_u64(static_cast<std::uint64_t>(x), static_cast<std::uint64_t>(y)));
      });
      return;
    case ScalarType::UInt64:
      binary_apply<std::uint64_t>(a, b, out, [&](std::uint64_t x, std::uint64_t y) {
        return ipow_u64(x, y);
      });
      return;
    case ScalarType::Int8:
      binary_apply<std::int8_t>(a, b, out, [&](std::int8_t x, std::int8_t y) {
        if (y < 0) {  // integer power of a negative exponent: 1 -> 1, -1 -> +-1, everything else truncates to 0 (as ATen)
          if (x == 1) return static_cast<decltype(x)>(1);
          if (x == -1) return static_cast<decltype(x)>((y & 1) ? -1 : 1);
          return static_cast<decltype(x)>(0);
        }
        std::int8_t acc = 1;
        std::int8_t base = x;
        std::uint64_t exp = static_cast<std::uint64_t>(y);
        while (exp > 0) {
          if ((exp & 1ULL) != 0ULL) acc = static_cast<std::int8_t>(acc * base);
          exp >>= 1ULL;
          if (exp > 0) base = static_cast<std::int8_t>(base * base);
        }
        return acc;
      });
      return;
    case ScalarType::Int16:
      binary_apply<std::int16_t>(a, b, out, [&](std::int16_t x, std::int16_t y) {
        if (y < 0) {  // integer power of a negative exponent: 1 -> 1, -1 -> +-1, everything else truncates to 0 (as ATen)
          if (x == 1) return static_cast<decltype(x)>(1);
          if (x == -1) return static_cast<decltype(x)>((y & 1) ? -1 : 1);
          return static_cast<decltype(x)>(0);
        }
        std::int16_t acc = 1;
        std::int16_t base = x;
        std::uint64_t exp = static_cast<std::uint64_t>(y);
        while (exp > 0) {
          if ((exp & 1ULL) != 0ULL) acc = static_cast<std::int16_t>(acc * base);
          exp >>= 1ULL;
          if (exp > 0) base = static_cast<std::int16_t>(base * base);
        }
        return acc;
      });
      return;
    case ScalarType::Int32:
      binary_apply<std::int32_t>(a, b, out, [&](std::int32_t x, std::int32_t y) {
        if (y < 0) {  // integer power of a negative exponent: 1 -> 1, -1 -> +-1, everything else truncates to 0 (as ATen)
          if (x == 1) return static_cast<decltype(x)>(1);
          if (x == -1) return static_cast<decltype(x)>((y & 1) ? -1 : 1);
          return static_cast<decltype(x)>(0);
        }
        std::int32_t acc = 1;
        std::int32_t base = x;
        std::uint64_t exp = static_cast<std::uint64_t>(y);
        while (exp > 0) {
          if ((exp & 1ULL) != 0ULL) acc = static_cast<std::int32_t>(acc * base);
          exp >>= 1ULL;
          if (exp > 0) base = static_cast<std::int32_t>(base * base);
        }
        return acc;
      });
      return;
    case ScalarType::Int64:
      binary_apply<std::int64_t>(a, b, out, [&](std::int64_t x, std::int64_t y) {
        if (y < 0) {  // integer power of a negative exponent: 1 -> 1, -1 -> +-1, everything else truncates to 0 (as ATen)
          if (x == 1) return static_cast<decltype(x)>(1);
          if (x == -1) return static_cast<decltype(x)>((y & 1) ? -1 : 1);
          return static_cast<decltype(x)>(0);
        }
        std::int64_t acc = 1;
        std::int64_t base = x;
        std::uint64_t exp = static_cast<std::uint64_t>(y);
        while (exp > 0) {
          if ((exp & 1ULL) != 0ULL) acc = static_cast<std::int64_t>(acc * base);
          exp >>= 1ULL;
          if (exp > 0) base = static_cast<std::int64_t>(base * base);
        }
        return acc;
      });
      return;
    default: throw_error("pow: dtype not implemented");
  }
}

template <class T>
static T iabs(T x) { return x < 0 ? (T)(-x) : x; }

void abs(const Series& a, Series& out) {
  switch (a.scalar_type()) {
    case ScalarType::Float64: unary_apply<double>(a,out,[](double x){ return std::fabs(x); }); return;
    case ScalarType::Float32: unary_apply<float>(a,out,[](float x){ return std::fabs(x); }); return;
    case ScalarType::Float16: unary_half_apply<Float16>(a,out,[](float x){ return std::fabs(x); }, float16_from_float, float16_to_float); return;
    case ScalarType::BFloat16: unary_half_apply<BFloat16>(a,out,[](float x){ return std::fabs(x); }, bfloat16_from_float, bfloat16_to_float); return;
    case ScalarType::Int8: unary_apply<std::int8_t>(a,out,[](std::int8_t x){ return iabs(x); }); return;
    case ScalarType::Int16: unary_apply<std::int16_t>(a,out,[](std::int16_t x){ return iabs(x); }); return;
    case ScalarType::Int32: unary_apply<std::int32_t>(a,out,[](std::int32_t x){ return iabs(x); }); return;
    case ScalarType::Int64: unary_apply<std::int64_t>(a,out,[](std::int64_t x){ return iabs(x); }); return;
    default: throw_error("abs: dtype not implemented");
  }
}

template <class T>
static T isign(T x) { return (T)((x>0) - (x<0)); }

void sign(const Series& a, Series& out) {
  switch (a.scalar_type()) {
    case ScalarType::Float64: unary_apply<double>(a,out,[](double x){ return (x>0) - (x<0); }); return;
    case ScalarType::Float32: unary_apply<float>(a,out,[](float x){ return (x>0) - (x<0); }); return;
    case ScalarType::Float16: unary_half_apply<Float16>(a,out,[](float x){ return (x>0) - (x<0); }, float16_from_float, float16_to_float); return;
    case ScalarType::BFloat16: unary_half_apply<BFloat16>(a,out,[](float x){ return (x>0) - (x<0); }, bfloat16_from_float, bfloat16_to_float); return;
    case ScalarType::Int8: unary_apply<std::int8_t>(a,out,[](std::int8_t x){ return isign(x); }); return;
    case ScalarType::UInt8: unary_apply<std::uint8_t>(a,out,[](std::uint8_t x){ return (std::uint8_t)(x!=0); }); return;
    case ScalarType::Int16: unary_apply<std::int16_t>(a,out,[](std::int16_t x){ return isign(x); }); return;
    case ScalarType::UInt16: unary_apply<std::uint16_t>(a,out,[](std::uint16_t x){ return (std::uint16_t)(x!=0); }); return;
    case ScalarType::Int32: unary_apply<std::int32_t>(a,out,[](std::int32_t x){ return isign(x); }); return;
    case ScalarType::UInt32: unary_apply<std::uint32_t>(a,out,[](std::uint32_t x){ return (std::uint32_t)(x!=0); }); return;
    case ScalarType::Int64: unary_apply<std::int64_t>(a,out,[](std::int64_t x){ return isign(x); }); return;
    case ScalarType::UInt64: unary_apply<std::uint64_t>(a,out,[](std::uint64_t x){ return (std::uint64_t)(x!=0); }); return;
    default: throw_error("sign: dtype not implemented");
  }
}

} // namespace pluss::codem::native::cpu
