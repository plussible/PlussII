// Compiled only where PLUSS_HAS_HWY is 1 (Linux and Windows, where the dependency pack carries Highway); on macOS the system library
// does this work and this file is empty.
#if defined(PLUSS_HAS_HWY) && PLUSS_HAS_HWY

#include "CodeM/native/cpu/HwyKernels.h"

#include <cmath>
#include <cstddef>

// This file is compiled once for every instruction set the compiler can target, and the run-time choice picks one.
#undef HWY_TARGET_INCLUDE
#define HWY_TARGET_INCLUDE "CodeM/native/cpu/HwyKernels.cpp"
#include "hwy/foreach_target.h"  // must come before highway.h
#include "hwy/highway.h"
#include "hwy/contrib/math/math-inl.h"

HWY_BEFORE_NAMESPACE();
namespace pluss::codem::native::cpu::hwy_impl {
namespace HWY_NAMESPACE {
namespace hn = hwy::HWY_NAMESPACE;

// ---- exact operations: the same bits as the scalar operation -------------------------------------------------------------------

template <class T, class VecOp, class ScalarOp>
void Binary(const T* a, const T* b, T* o, size_t n, VecOp vop, ScalarOp sop) {
  const hn::ScalableTag<T> d;
  const size_t lanes = hn::Lanes(d);
  size_t i = 0;
  for (; i + lanes <= n; i += lanes) hn::StoreU(vop(d, hn::LoadU(d, a + i), hn::LoadU(d, b + i)), d, o + i);
  for (; i < n; ++i) o[i] = sop(a[i], b[i]);
}

template <class T, class VecOp, class ScalarOp>
void Unary(const T* x, T* o, size_t n, VecOp vop, ScalarOp sop) {
  const hn::ScalableTag<T> d;
  const size_t lanes = hn::Lanes(d);
  size_t i = 0;
  for (; i + lanes <= n; i += lanes) hn::StoreU(vop(d, hn::LoadU(d, x + i)), d, o + i);
  for (; i < n; ++i) o[i] = sop(x[i]);
}

#define PLUSS_BINARY(NAME, VEC, SCALAR)                                                                                          \
  void NAME##F32(const float* a, const float* b, float* o, size_t n) {                                                           \
    Binary(a, b, o, n, [](auto d, auto x, auto y) HWY_ATTR { return VEC(x, y); }, [](float x, float y) { return SCALAR; });              \
  }                                                                                                                              \
  void NAME##F64(const double* a, const double* b, double* o, size_t n) {                                                        \
    Binary(a, b, o, n, [](auto d, auto x, auto y) HWY_ATTR { return VEC(x, y); }, [](double x, double y) { return SCALAR; });            \
  }
PLUSS_BINARY(Add, hn::Add, x + y)
PLUSS_BINARY(Sub, hn::Sub, x - y)
PLUSS_BINARY(Mul, hn::Mul, x * y)
PLUSS_BINARY(Div, hn::Div, x / y)
#undef PLUSS_BINARY

// relu passes a not-a-number through, as the scalar kernel does; negative zero becomes positive zero.
#define PLUSS_UNARY(NAME, VEC, SCALAR)                                                                                           \
  void NAME##F32(const float* x, float* o, size_t n) {                                                                           \
    Unary(x, o, n, [](auto d, auto v) HWY_ATTR { return VEC; }, [](float s) { return SCALAR; });                                          \
  }                                                                                                                              \
  void NAME##F64(const double* x, double* o, size_t n) {                                                                         \
    Unary(x, o, n, [](auto d, auto v) HWY_ATTR { return VEC; }, [](double s) { return SCALAR; });                                         \
  }
PLUSS_UNARY(Neg, hn::Neg(v), -s)
PLUSS_UNARY(Abs, hn::Abs(v), std::fabs(s))
PLUSS_UNARY(Sqrt, hn::Sqrt(v), std::sqrt(s))
PLUSS_UNARY(Relu, hn::IfThenElse(hn::Or(hn::Gt(v, hn::Zero(d)), hn::IsNaN(v)), v, hn::Zero(d)), (s > 0 || s != s) ? s : 0)
#undef PLUSS_UNARY

// ---- float32 functions computed in float64 and rounded once --------------------------------------------------------------------
// Each vector of float32 values is widened to float64, the float64 function runs, and the result is narrowed once. The float64
// functions have an error of up to four units in the last place of a float64 (a billionth of one float32 unit), so the float32
// result is the correctly rounded value except in the rarest cases. A vector with any value outside the function's checked range
// goes through the C library value by value instead, which also gives the exact answer for not-a-number, infinity and zero.

template <class DomainFn, class VecFn, class ScalarFn>
void ViaDouble(const float* x, float* o, size_t n, DomainFn domain, VecFn fn, ScalarFn scalar) {
  const hn::ScalableTag<double> dd;
  const hn::Rebind<float, decltype(dd)> df;
  const size_t lanes = hn::Lanes(dd);
  size_t i = 0;
  for (; i + lanes <= n; i += lanes) {
    const auto v = hn::PromoteTo(dd, hn::LoadU(df, x + i));
    if (HWY_LIKELY(hn::AllTrue(dd, domain(dd, v)))) {
      hn::StoreU(hn::DemoteTo(df, fn(dd, v)), df, o + i);
    } else {
      for (size_t k = 0; k < lanes; ++k) o[i + k] = scalar(x[i + k]);
    }
  }
  for (; i < n; ++i) o[i] = scalar(x[i]);
}

#define PLUSS_VIA_DOUBLE(NAME, DOMAIN, VEC, SCALAR)                                                                              \
  void NAME##F32(const float* x, float* o, size_t n) {                                                                           \
    ViaDouble(x, o, n, [](auto d, auto v) HWY_ATTR { return DOMAIN; }, [](auto d, auto v) HWY_ATTR { return VEC; }, [](float s) { return SCALAR; }); \
  }
// Ranges: the float64 function is valid over the whole range, and the range is narrowed to where the float32 result is neither
// infinite nor a not-a-number, so that the library handles the edges.
// A function with f(-0) = -0 and f(+0) = +0 returns the input where it is zero, so the sign of a zero is kept.
#define PLUSS_KEEP_ZERO(EXPR) hn::IfThenElse(hn::Eq(v, hn::Zero(d)), v, EXPR)
#define PLUSS_BETWEEN(LO, HI) hn::And(hn::Gt(v, hn::Set(d, LO)), hn::Lt(v, hn::Set(d, HI)))
PLUSS_VIA_DOUBLE(Exp, PLUSS_BETWEEN(-103.0, 88.0), hn::Exp(d, v), std::exp(s))
PLUSS_VIA_DOUBLE(Exp2, PLUSS_BETWEEN(-149.0, 127.0), hn::Exp2(d, v), std::exp2(s))
PLUSS_VIA_DOUBLE(Expm1, PLUSS_BETWEEN(-100.0, 88.0), PLUSS_KEEP_ZERO(hn::Expm1(d, v)), std::expm1(s))
PLUSS_VIA_DOUBLE(Log, PLUSS_BETWEEN(0.0, 3.0e38), hn::Log(d, v), std::log(s))
PLUSS_VIA_DOUBLE(Log2, PLUSS_BETWEEN(0.0, 3.0e38), hn::Log2(d, v), std::log2(s))
PLUSS_VIA_DOUBLE(Log10, PLUSS_BETWEEN(0.0, 3.0e38), hn::Log10(d, v), std::log10(s))
PLUSS_VIA_DOUBLE(Log1p, PLUSS_BETWEEN(-1.0, 3.0e38), PLUSS_KEEP_ZERO(hn::Log1p(d, v)), std::log1p(s))
PLUSS_VIA_DOUBLE(Sin, PLUSS_BETWEEN(-39000.0, 39000.0), PLUSS_KEEP_ZERO(hn::Sin(d, v)), std::sin(s))
PLUSS_VIA_DOUBLE(Cos, PLUSS_BETWEEN(-39000.0, 39000.0), hn::Cos(d, v), std::cos(s))
PLUSS_VIA_DOUBLE(Tanh, PLUSS_BETWEEN(-100.0, 100.0), PLUSS_KEEP_ZERO(hn::Tanh(d, v)), std::tanh(s))
PLUSS_VIA_DOUBLE(Sinh, PLUSS_BETWEEN(-88.0, 88.0), PLUSS_KEEP_ZERO(hn::Sinh(d, v)), std::sinh(s))
#undef PLUSS_BETWEEN
#undef PLUSS_KEEP_ZERO
#undef PLUSS_VIA_DOUBLE

const char* TargetOf() { return hwy::TargetName(HWY_TARGET); }

}  // namespace HWY_NAMESPACE
}  // namespace pluss::codem::native::cpu::hwy_impl
HWY_AFTER_NAMESPACE();

#if HWY_ONCE
namespace pluss::codem::native::cpu::hwy_impl {
HWY_EXPORT(AddF32); HWY_EXPORT(AddF64); HWY_EXPORT(SubF32); HWY_EXPORT(SubF64);
HWY_EXPORT(MulF32); HWY_EXPORT(MulF64); HWY_EXPORT(DivF32); HWY_EXPORT(DivF64);
HWY_EXPORT(NegF32); HWY_EXPORT(NegF64); HWY_EXPORT(AbsF32); HWY_EXPORT(AbsF64);
HWY_EXPORT(SqrtF32); HWY_EXPORT(SqrtF64); HWY_EXPORT(ReluF32); HWY_EXPORT(ReluF64);
HWY_EXPORT(ExpF32); HWY_EXPORT(Exp2F32); HWY_EXPORT(Expm1F32); HWY_EXPORT(LogF32); HWY_EXPORT(Log2F32);
HWY_EXPORT(Log10F32); HWY_EXPORT(Log1pF32); HWY_EXPORT(SinF32); HWY_EXPORT(CosF32); HWY_EXPORT(TanhF32); HWY_EXPORT(SinhF32);
HWY_EXPORT(TargetOf);
}  // namespace pluss::codem::native::cpu::hwy_impl

namespace pluss::codem::native::cpu::hwy_kernels {

const char* target_name() { return HWY_DYNAMIC_DISPATCH(hwy_impl::TargetOf)(); }

#define PLUSS_PUBLIC_BINARY(NAME, IMPL)                                                                                          \
  void NAME(const float* a, const float* b, float* o, std::size_t n) { HWY_DYNAMIC_DISPATCH(hwy_impl::IMPL##F32)(a, b, o, n); } \
  void NAME(const double* a, const double* b, double* o, std::size_t n) { HWY_DYNAMIC_DISPATCH(hwy_impl::IMPL##F64)(a, b, o, n); }
PLUSS_PUBLIC_BINARY(add, Add)
PLUSS_PUBLIC_BINARY(sub, Sub)
PLUSS_PUBLIC_BINARY(mul, Mul)
PLUSS_PUBLIC_BINARY(div, Div)
#undef PLUSS_PUBLIC_BINARY

#define PLUSS_PUBLIC_UNARY(NAME, IMPL)                                                                                           \
  void NAME(const float* x, float* o, std::size_t n) { HWY_DYNAMIC_DISPATCH(hwy_impl::IMPL##F32)(x, o, n); }                     \
  void NAME(const double* x, double* o, std::size_t n) { HWY_DYNAMIC_DISPATCH(hwy_impl::IMPL##F64)(x, o, n); }
PLUSS_PUBLIC_UNARY(neg, Neg)
PLUSS_PUBLIC_UNARY(abs, Abs)
PLUSS_PUBLIC_UNARY(relu, Relu)
PLUSS_PUBLIC_UNARY(sqrt, Sqrt)
#undef PLUSS_PUBLIC_UNARY

#define PLUSS_PUBLIC_F32(NAME, IMPL) \
  void NAME(const float* x, float* o, std::size_t n) { HWY_DYNAMIC_DISPATCH(hwy_impl::IMPL##F32)(x, o, n); }
PLUSS_PUBLIC_F32(exp, Exp)
PLUSS_PUBLIC_F32(exp2, Exp2)
PLUSS_PUBLIC_F32(expm1, Expm1)
PLUSS_PUBLIC_F32(log, Log)
PLUSS_PUBLIC_F32(log2, Log2)
PLUSS_PUBLIC_F32(log10, Log10)
PLUSS_PUBLIC_F32(log1p, Log1p)
PLUSS_PUBLIC_F32(sin, Sin)
PLUSS_PUBLIC_F32(cos, Cos)
PLUSS_PUBLIC_F32(tanh, Tanh)
PLUSS_PUBLIC_F32(sinh, Sinh)
#undef PLUSS_PUBLIC_F32

}  // namespace pluss::codem::native::cpu::hwy_kernels
#endif  // HWY_ONCE

#endif  // PLUSS_HAS_HWY
