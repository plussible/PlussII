#include "CodeM/native/cuda/ElementwiseOps.h"

#include "CodeM/native/cuda/BaselineOps.h"
#include "CodeM/native/cuda/CUDARuntime.h"

#include <cctype>
#include <cstdlib>

namespace pluss::codem::native::cuda {
namespace {

bool ieq_(const char* a, const char* b) noexcept {
  if (a == nullptr || b == nullptr) return false;
  while (*a != '\0' && *b != '\0') {
    if (std::tolower(static_cast<unsigned char>(*a)) != std::tolower(static_cast<unsigned char>(*b))) {
      return false;
    }
    ++a;
    ++b;
  }
  return *a == '\0' && *b == '\0';
}

bool parse_bool_env_(const char* name, bool default_value) noexcept {
  const char* raw = std::getenv(name);
  if (raw == nullptr || *raw == '\0') {
    return default_value;
  }
  if (ieq_(raw, "1") || ieq_(raw, "true") || ieq_(raw, "yes") || ieq_(raw, "on")) {
    return true;
  }
  if (ieq_(raw, "0") || ieq_(raw, "false") || ieq_(raw, "no") || ieq_(raw, "off")) {
    return false;
  }
  return default_value;
}

bool baseline_ready_() noexcept {
  return runtime_available() && native_baseline_enabled() && native_elementwise_enabled();
}

bool is_cuda_series_(const Series& s) noexcept {
  return s.platform() == Platform::CUDA;
}

// The types with device arithmetic: all but half, float8 and complex.
bool supports_numeric_dtype_(ScalarType dtype) noexcept {
  const DType type = dtype_of(dtype);
  return dtype == ScalarType::Bool || dtype == ScalarType::Float32 || dtype == ScalarType::Float64 || type.is_integral();
}

bool on_device_(const Series& s) noexcept {
  return s.platform() == Platform::CUDA && s.storage().location() == StorageLocation::CudaDevice;
}

} // namespace

bool native_elementwise_enabled() noexcept {
  return parse_bool_env_("PLUSS_CUDA_NATIVE_ELEMENTWISE", true);
}

bool native_elementwise_strict() noexcept {
  return parse_bool_env_("PLUSS_CUDA_NATIVE_ELEMENTWISE_STRICT", false);
}

bool supports_unary_elementwise_baseline(ScalarType dtype) noexcept {
  return (baseline_ready_() && supports_numeric_dtype_(dtype)) || (baseline_ready_() && dtype_of(dtype).is_complex());
}

bool supports_binary_elementwise_baseline(ScalarType lhs_dtype, ScalarType rhs_dtype) noexcept {
  return baseline_ready_() && lhs_dtype == rhs_dtype &&
      (supports_numeric_dtype_(lhs_dtype) || dtype_of(lhs_dtype).is_complex());
}

bool complex_op_supported(native::cpu::BinaryOpId op) noexcept {
  using native::cpu::BinaryOpId;
  return op == BinaryOpId::Add || op == BinaryOpId::Sub || op == BinaryOpId::Mul || op == BinaryOpId::Div ||
      op == BinaryOpId::Eq || op == BinaryOpId::Ne || op == BinaryOpId::Pow;
}

bool supports_unary_elementwise(const Series& a) noexcept {
  return on_device_(a) && supports_unary_elementwise_baseline(a.scalar_type());
}

bool supports_binary_elementwise(const Series& a, const Series& b) noexcept {
  return on_device_(a) && on_device_(b) && supports_binary_elementwise_baseline(a.scalar_type(), b.scalar_type());
}

bool supports_comparison_elementwise(const Series& a, const Series& b) noexcept {
  return supports_binary_elementwise(a, b);
}

bool supports_where_elementwise(const Series& cond, const Series& a, const Series& b) noexcept {
  return on_device_(cond) && cond.scalar_type() == ScalarType::Bool && supports_binary_elementwise(a, b);
}

#if !(defined(PLUSS_HAS_CUDA) && PLUSS_HAS_CUDA)
bool run_complex_part(ComplexPart, const Series&, Series&) {
  return false;
}

bool run_unary_elementwise(native::cpu::UnaryOpId, const Series&, Series&) {
  return false;
}

bool run_binary_elementwise(native::cpu::BinaryOpId, const Series&, const Series&, Series&) {
  return false;
}

bool run_where_elementwise(const Series&, const Series&, const Series&, Series&) {
  return false;
}

bool run_clamp(const Series&, double, double, Series&) { return false; }
bool run_lstm_step(const Series&, const Series&, const Series&, Series&, Series&, Series&) { return false; }
bool run_lstm_step_backward(const Series&, const Series&, const Series&, const Series&, const Series&, Series&, Series&) {
  return false;
}
bool run_activation_backward(bool, const Series&, const Series&, Series&) { return false; }
bool run_adam(const Series&, const Series&, const Series&, const Series&, Series&, Series&, Series&, double, double, double,
              double, double, double, double) { return false; }
bool run_bitwise(BitwiseOp, const Series&, const Series&, Series&) { return false; }
bool run_math(MathOp, const Series&, const Series&, Series&) { return false; }
bool run_cast(const Series&, Series&) { return false; }
bool run_remainder(const Series&, const Series&, Series&, bool) { return false; }
bool run_copy(const Series&, Series&) { return false; }
#endif

} // namespace pluss::codem::native::cuda
