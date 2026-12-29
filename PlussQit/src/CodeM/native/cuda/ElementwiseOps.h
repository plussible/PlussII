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

bool run_unary_elementwise(native::cpu::UnaryOpId op, const Series& a, Series& out);
bool run_binary_elementwise(native::cpu::BinaryOpId op, const Series& a, const Series& b, Series& out);
bool run_where_elementwise(const Series& cond, const Series& a, const Series& b, Series& out);
// `out` is contiguous and on the device; the inputs may be any view that broadcasts to it.
enum class BitwiseOp { And, Or, Xor, Not };
// Bool and the integers. Not reads only `a`.
bool run_bitwise(BitwiseOp op, const Series& a, const Series& b, Series& out);
bool run_clamp(const Series& a, double low, double high, Series& out);
// One LSTM step in a single kernel; see the definition. False when an operand is not a matrix of Float32 or Float64 with
// contiguous rows on the device.
bool run_lstm_step(const Series& gi, const Series& mm, const Series& c_prev, Series& packed, Series& h_out, Series& saved);
bool run_lstm_step_backward(const Series& saved, const Series& c_prev, const Series& up, const Series& dh, const Series& dc,
                            Series& dg, Series& dcp);
// The gradient of tanh (or sigmoid) from its output, in one pass; false when an operand is not a contiguous Float32 or
// Float64 Series on the device.
bool run_activation_backward(bool tanh_rule, const Series& g, const Series& y, Series& out);
// One Adam update into fresh buffers (new parameter, first and second moment). False when an operand is not a contiguous
// Float32 or Float64 Series on the device, in which case nothing was written.
bool run_adam(const Series& p, const Series& g, const Series& m, const Series& v, Series& p_out, Series& m_out,
              Series& v_out, double lr, double beta1, double beta2, double epsilon, double weight_decay,
              double b1_correction, double b2_correction);
// the remainder, or the truncated remainder (fmod) when `truncated`.
bool run_remainder(const Series& a, const Series& b, Series& out, bool truncated);
bool run_cast(const Series& in, Series& out);
// Abs, Angle, Real and Imag turn a complex `a` into a real `out` of its precision; Conj keeps the complex dtype.
enum class ComplexPart { Abs, Angle, Real, Imag, Conj };
bool run_complex_part(ComplexPart part, const Series& a, Series& out);
// The binary operations complex elements have: add, sub, mul, div, eq and ne.
bool complex_op_supported(native::cpu::BinaryOpId op) noexcept;
// float32 and float64, all of one dtype. Atan2 is atan(a / b); the others read only `a`.
enum class MathOp { Log2, Log10, Exp2, Cbrt, Atan2 };
bool run_math(MathOp op, const Series& a, const Series& b, Series& out);
// Element by element between any two views of the same shape and item size.
bool run_copy(const Series& in, Series& out);

} // namespace pluss::codem::native::cuda
