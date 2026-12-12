#pragma once

#include "CodeM/core/ScalarType.h"
#include "CodeM/core/SeriesSlim.h"
#include "CodeM/native/cpu/KernelTable.h"

namespace pluss::codem::native::cuda {

bool native_elementwise_enabled() noexcept;
bool native_elementwise_strict() noexcept;

bool supports_unary_elementwise_baseline(ScalarType dtype) noexcept;
bool supports_binary_elementwise_baseline(ScalarType lhs_dtype, ScalarType rhs_dtype) noexcept;

bool supports_unary_elementwise(const Series& a) noexcept;
bool supports_binary_elementwise(const Series& a, const Series& b) noexcept;
bool supports_comparison_elementwise(const Series& a, const Series& b) noexcept;
bool supports_where_elementwise(const Series& cond, const Series& a, const Series& b) noexcept;

bool run_unary_elementwise(native::cpu::UnaryOpId op, const Series& a, Series& out) noexcept;
bool run_binary_elementwise(native::cpu::BinaryOpId op, const Series& a, const Series& b, Series& out) noexcept;
bool run_where_elementwise(const Series& cond, const Series& a, const Series& b, Series& out) noexcept;
// `out` is contiguous and on the device; the inputs may be any view that broadcasts to it.
enum class BitwiseOp { And, Or, Xor, Not };
// Bool and the integers. Not reads only `a`.
bool run_bitwise(BitwiseOp op, const Series& a, const Series& b, Series& out) noexcept;
bool run_clamp(const Series& a, double low, double high, Series& out) noexcept;
// the remainder, or the truncated remainder (fmod) when `truncated`.
bool run_remainder(const Series& a, const Series& b, Series& out, bool truncated) noexcept;
bool run_cast(const Series& in, Series& out) noexcept;
// Abs, Angle, Real and Imag turn a complex `a` into a real `out` of its precision; Conj keeps the complex dtype.
enum class ComplexPart { Abs, Angle, Real, Imag, Conj };
bool run_complex_part(ComplexPart part, const Series& a, Series& out) noexcept;
// The binary operations complex elements have: add, sub, mul, div, eq and ne.
bool complex_op_supported(native::cpu::BinaryOpId op) noexcept;
// float32 and float64, all of one dtype. Atan2 is atan(a / b); the others read only `a`.
enum class MathOp { Log2, Log10, Exp2, Cbrt, Atan2 };
bool run_math(MathOp op, const Series& a, const Series& b, Series& out) noexcept;
// Element by element between any two views of the same shape and item size.
bool run_copy(const Series& in, Series& out) noexcept;

} // namespace pluss::codem::native::cuda
