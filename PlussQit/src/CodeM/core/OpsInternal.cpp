#include "CodeM/native/cpu/ScalarSpan.h"
#include <pluss/detail/result_read.h>
#include <optional>
#include "MSharp/Parallel.h"
#include "CodeM/core/Errors.h"
#include "CodeM/native/cuda/SpecialOps.h"

namespace pluss::msharp {

std::atomic<unsigned>& active_tasks() noexcept {
  static std::atomic<unsigned> count{0};
  return count;
}

bool& parallel_worker_flag() noexcept {
  thread_local bool flag = false;
  return flag;
}

std::atomic<int>& loops_active() noexcept {
  static std::atomic<int> count{0};
  return count;
}

bool& pool_thread_flag() noexcept {
  thread_local bool flag = false;
  return flag;
}

std::atomic<bool>& stop_requested_flag() noexcept {
  static std::atomic<bool> flag{false};
  return flag;
}

[[noreturn]] void throw_stop_requested() {
  stop_requested_flag().store(false, std::memory_order_relaxed);
  PLUSS_FAIL("pluss: interrupted");
}

}  // namespace pluss::msharp
#include "CodeM/core/GpuFallback.h"
#include "CodeM/core/OpsInternal.h"

// OpsInternal.cpp defines Series member functions; it requires the full Series type.
#include "CodeM/core/Series.h"
// Series::rrelu() has no ops_internal free function (its fused single-node
// form lives in compat/Invoke.cpp), so it forwards through the same
// _compat::invoke registry the generated gelu()/leaky_relu() wrappers use.
#include "CodeM/compat/Invoke.h"

#include <algorithm>
#include <array>
#include <cctype>
#include <cmath>
#include <cstdlib>
#include <cstring>
#include <limits>
#include <span>
#include <string_view>
#include <type_traits>
#include <unordered_map>
#include <unordered_set>
#include "CodeM/core/Errors.h"
#include "CodeM/core/TypePromotion.h"
#include "CodeM/native/cpu/ReduceKernels.h"
#include "CodeM/native/cpu/WhereClampKernels.h"
#include "CodeM/native/cpu/ActivationKernels.h"
#include "CodeM/native/cpu/MaskedSelect.h"
#include "CodeM/native/cpu/UnaryFastOps.h"
#include "CodeM/native/cpu/SoftmaxKernels.h"
#include "CodeM/native/cpu/ScatterKernels.h"
#include "CodeM/native/cpu/ScatterOps.h"
#include "CodeM/native/cpu/Reductions.h"
#include "CodeM/native/cpu/GatherScatterKernels.h"
#include "CodeM/native/cpu/ConcatStackKernels.h"
#include "CodeM/native/cpu/CumKernels.h"
#include "CodeM/native/cpu/AdvancedIndexingKernels.h"
#include "CodeM/native/cpu/IndexingExtras.h"
#include "CodeM/native/cpu/GroupedReductions.h"
#include "CodeM/core/SeriesIterator.h"
#include "CodeM/core/ViewInvariants.h"
#include "CodeM/core/SeriesTape.h"
#if __has_include(<execinfo.h>)
#include <execinfo.h>
#define PLUSS_HAVE_EXECINFO 1
#endif
#include <cstdio>
#include <cstdlib>
#include <mutex>
#include <set>
#include "CodeM/native/cpu/KernelTable.h"
#include "CodeM/native/IntegerOps.h"
#include "CodeM/native/cuda/SpecialOps.h"
#include "CodeM/native/cpu/ArithmeticKernels.h"
#include "CodeM/native/cpu/BitwiseKernels.h"
#include "CodeM/native/cpu/UnaryBasicOps.h"
#include "CodeM/native/cpu/UnaryMathKernels.h"
#include "CodeM/native/cpu/UnaryMoreKernels.h"
#include "CodeM/native/cpu/UnaryExtraMathKernels.h"
#include "CodeM/native/cpu/BinaryExtraMathKernels.h"
#include "CodeM/native/mps/Elementwise.h"
#include "CodeM/native/mps/BufferCache.h"
#include "CodeM/native/cuda/CUDARuntime.h"
#include "CodeM/native/cuda/ElementwiseOps.h"
#include "CodeM/native/cuda/TensorOps.h"
#include "CodeM/native/cuda/FactoryOps.h"
#include "CodeM/native/cuda/ReductionOps.h"
#include "CodeM/native/cuda/ScanOps.h"
#include "CodeM/native/cuda/MaskingOps.h"
#include "CodeM/native/cuda/BitwiseOps.h"
#include "CodeM/native/cuda/ComposeOps.h"
#include "CodeM/native/cuda/CountingOps.h"
#include "CodeM/native/cuda/IndexingOps.h"
#include "CodeM/native/cuda/ScatterGatherOps.h"
#include "CodeM/native/mps/Gather.h"
#include "CodeM/native/mps/Special.h"
#include "CodeM/native/mps/MPSRuntime.h"
#include "CodeM/native/mps/Cast.h"
#include "CodeM/native/IntegerOps.h"
#include "CodeM/native/cuda/SpecialOps.h"
#include "CodeM/native/mps/Cum.h"
#include "CodeM/native/mps/Reductions.h"
#include "CodeM/native/mps/Scatter.h"
#include "CodeM/native/mps/Nonzero.h"
#include "CodeM/core/Complex.h"
#include "CodeM/core/Half.h"
#include "pluss/codem/stack_array.h"
#include "pluss/codem/series_factory.h"
#include "pluss/tils/kit/rng_seed.h"

#ifdef PLUSS_ENABLE_TORCH
#include "pluss/codem/torch_interop.h"
#endif

namespace pluss::codem {
Series index_on_device(const Series& index, std::int64_t dim_size);
}

namespace pluss::codem {
static bool cpu_fp8(const Series& a) {
  return a.platform() == Platform::CPU &&
      (a.scalar_type() == ScalarType::Float8E4M3FN || a.scalar_type() == ScalarType::Float8E5M2);
}
static bool cpu_unsigned(const Series& a) {
  const auto t = a.scalar_type();
  return a.platform() == Platform::CPU && (t == ScalarType::UInt8 || t == ScalarType::UInt16 ||
      t == ScalarType::UInt32 || t == ScalarType::UInt64);
}
}

namespace pluss::codem::ops_internal {

// An MPS fallback that casts to Float32 and back is only valid for real dtypes: casting a complex value to Float32 drops its
// imaginary part. A complex input that has no native MPS kernel must fail loudly instead.
static inline bool mps_float32_fallback_valid_(ScalarType dt) { return !dtype_of(dt).is_complex(); }
// Integer (non-bool) dtype: rounding ops are the identity and NaN/Inf predicates are false.
static inline bool mps_exact_int_(const Series& a) {
  return a.platform() == Platform::MPS && (a.scalar_type() == ScalarType::Int32 || a.scalar_type() == ScalarType::Int64);
}

static inline bool is_int_value_dtype_(ScalarType dt) {
  return dtype_of(dt).is_integral() && dt != ScalarType::Bool;
}


namespace {

thread_local std::vector<Platform> g_platform_scope_stack;

const char* platform_name_(Platform p) noexcept {
  switch (p) {
    case Platform::CPU: return "CPU";
    case Platform::CUDA: return "CUDA";
    case Platform::MPS: return "MPS";
    default: return "UNKNOWN";
  }
}

bool parse_bool_env_(const char* name, bool default_value) noexcept {
  const char* raw = std::getenv(name);
  if (raw == nullptr || *raw == '\0') {
    return default_value;
  }
  auto eq_lit = [&](const char* lit) noexcept {
    const char* a = raw;
    const char* b = lit;
    while (*a != '\0' && *b != '\0') {
      if (std::tolower(static_cast<unsigned char>(*a)) !=
          std::tolower(static_cast<unsigned char>(*b))) {
        return false;
      }
      ++a;
      ++b;
    }
    return *a == '\0' && *b == '\0';
  };
  if (eq_lit("1") || eq_lit("true") || eq_lit("yes") || eq_lit("on")) {
    return true;
  }
  if (eq_lit("0") || eq_lit("false") || eq_lit("no") || eq_lit("off")) {
    return false;
  }
  return default_value;
}

bool mps_native_take_put_enabled_() noexcept {
  return parse_bool_env_("PLUSS_MPS_NATIVE_TAKE_PUT", true);
}

bool mps_exact_f32_roundtrip_lane_dtype_(ScalarType dtype) noexcept {
  switch (dtype) {
    case ScalarType::Float32:
    case ScalarType::Float16:
    case ScalarType::BFloat16:
    case ScalarType::Bool:
    case ScalarType::Int8:
    case ScalarType::UInt8:
    case ScalarType::Int16:
    case ScalarType::UInt16:
      return true;
    default:
      return false;
  }
}

ScalarType stable_special_work_dtype_(const Series& input) {
  if (input.platform() == Platform::MPS) {
    return ScalarType::Float32;
  }
  if (input.scalar_type() == ScalarType::Float64) {
    return ScalarType::Float64;
  }
  return ScalarType::Float32;
}

Series stable_erfc_piecewise_(const Series& x) {
  PLUSS_CHECK(
      x.scalar_type() == ScalarType::Float32 || x.scalar_type() == ScalarType::Float64,
      "stable_erfc_piecewise_: expected float32 or float64 working dtype");
  const double tiny =
      (x.scalar_type() == ScalarType::Float64) ? 1e-300 : std::numeric_limits<float>::min();
  constexpr double erx = 8.45062911510467529297e-01;
  constexpr double pp0 = 1.28379167095512558561e-01;
  constexpr double pp1 = -3.25042107247001499370e-01;
  constexpr double pp2 = -2.84817495755985104766e-02;
  constexpr double pp3 = -5.77027029648944159157e-03;
  constexpr double pp4 = -2.37630166566501626084e-05;
  constexpr double qq1 = 3.97917223959155352819e-01;
  constexpr double qq2 = 6.50222499887672944485e-02;
  constexpr double qq3 = 5.08130628187576562776e-03;
  constexpr double qq4 = 1.32494738004321644526e-04;
  constexpr double qq5 = -3.96022827877536812320e-06;
  constexpr double pa0 = -2.36211856075265944077e-03;
  constexpr double pa1 = 4.14856118683748331666e-01;
  constexpr double pa2 = -3.72207876035701323847e-01;
  constexpr double pa3 = 3.18346619901161753674e-01;
  constexpr double pa4 = -1.10894694282396677476e-01;
  constexpr double pa5 = 3.54783043256182359371e-02;
  constexpr double pa6 = -2.16637559486879084300e-03;
  constexpr double qa1 = 1.06420880400844228286e-01;
  constexpr double qa2 = 5.40397917702171048937e-01;
  constexpr double qa3 = 7.18286544141962662868e-02;
  constexpr double qa4 = 1.26171219808761642112e-01;
  constexpr double qa5 = 1.36370839120290507362e-02;
  constexpr double qa6 = 1.19844998467991074170e-02;
  constexpr double ra0 = -9.86494403484714822705e-03;
  constexpr double ra1 = -6.93858572707181764372e-01;
  constexpr double ra2 = -1.05586262253232909814e+01;
  constexpr double ra3 = -6.23753324503260060396e+01;
  constexpr double ra4 = -1.62396669462573470355e+02;
  constexpr double ra5 = -1.84605092906711035994e+02;
  constexpr double ra6 = -8.12874355063065934246e+01;
  constexpr double ra7 = -9.81432934416914548592e+00;
  constexpr double sa1 = 1.96512716674392571292e+01;
  constexpr double sa2 = 1.37657754143519042600e+02;
  constexpr double sa3 = 4.34565877475229228821e+02;
  constexpr double sa4 = 6.45387271733267880336e+02;
  constexpr double sa5 = 4.29008140027567833386e+02;
  constexpr double sa6 = 1.08635005541779435134e+02;
  constexpr double sa7 = 6.57024977031928170135e+00;
  constexpr double sa8 = -6.04244152148580987438e-02;
  constexpr double rb0 = -9.86494292470009928597e-03;
  constexpr double rb1 = -7.99283237680523006574e-01;
  constexpr double rb2 = -1.77579549177547519889e+01;
  constexpr double rb3 = -1.60636384855821916062e+02;
  constexpr double rb4 = -6.37566443368389627722e+02;
  constexpr double rb5 = -1.02509513161107724954e+03;
  constexpr double rb6 = -4.83519191608651397019e+02;
  constexpr double sb1 = 3.03380607434824582924e+01;
  constexpr double sb2 = 3.25792512996573918826e+02;
  constexpr double sb3 = 1.53672958608443695994e+03;
  constexpr double sb4 = 3.19985821950859553908e+03;
  constexpr double sb5 = 2.55305040643316442583e+03;
  constexpr double sb6 = 4.74528541206955367215e+02;
  constexpr double sb7 = -2.24409524465858183362e+01;

  const Series absx = x.abs();
  const Series nan_mask = x.isnan();
  const Series inf_mask = x.isinf();
  const Series neg = x.lt(0.0);
  const Series zero = x.mul(0.0);
  const auto const_like = [&](double c) { return zero.add(c); };

  const Series z = absx.square();
  const Series r_small = z.mul(pp4).add(pp3).mul(z).add(pp2).mul(z).add(pp1).mul(z).add(pp0);
  const Series s_small =
      z.mul(qq5).add(qq4).mul(z).add(qq3).mul(z).add(qq2).mul(z).add(qq1).mul(z).add(1.0);
  const Series y_small_core = r_small.div(s_small);
  const Series y_small_lo = x.mul(y_small_core).add(x).mul(-1.0).add(1.0);
  const Series y_small_hi = x.mul(y_small_core).add(x.sub(0.5)).mul(-1.0).add(0.5);
  Series y_small = where(x.lt(0.25), y_small_lo, y_small_hi);
  y_small = where(absx.lt(std::ldexp(1.0, -56)), x.mul(-1.0).add(1.0), y_small);

  const Series s_mid = absx.sub(1.0);
  const Series p_mid =
      s_mid.mul(pa6).add(pa5).mul(s_mid).add(pa4).mul(s_mid).add(pa3).mul(s_mid).add(pa2).mul(s_mid).add(pa1).mul(s_mid).add(pa0);
  const Series q_mid =
      s_mid.mul(qa6).add(qa5).mul(s_mid).add(qa4).mul(s_mid).add(qa3).mul(s_mid).add(qa2).mul(s_mid).add(qa1).mul(s_mid).add(1.0);
  const Series mid_ratio = p_mid.div(q_mid);
  const Series y_mid_pos = const_like(1.0 - erx).sub(mid_ratio);
  const Series y_mid_neg = const_like(1.0 + erx).add(mid_ratio);
  const Series y_mid = where(neg, y_mid_neg, y_mid_pos);

  const Series inv_z = z.reciprocal();
  const Series r_tail_a = inv_z.mul(ra7).add(ra6).mul(inv_z).add(ra5).mul(inv_z).add(ra4).mul(inv_z).add(ra3).mul(inv_z).add(ra2).mul(inv_z).add(ra1).mul(inv_z).add(ra0);
  const Series s_tail_a = inv_z.mul(sa8).add(sa7).mul(inv_z).add(sa6).mul(inv_z).add(sa5).mul(inv_z).add(sa4).mul(inv_z).add(sa3).mul(inv_z).add(sa2).mul(inv_z).add(sa1).mul(inv_z).add(1.0);
  const Series r_tail_b = inv_z.mul(rb6).add(rb5).mul(inv_z).add(rb4).mul(inv_z).add(rb3).mul(inv_z).add(rb2).mul(inv_z).add(rb1).mul(inv_z).add(rb0);
  const Series s_tail_b = inv_z.mul(sb7).add(sb6).mul(inv_z).add(sb5).mul(inv_z).add(sb4).mul(inv_z).add(sb3).mul(inv_z).add(sb2).mul(inv_z).add(sb1).mul(inv_z).add(1.0);
  const Series use_a = absx.lt(2.8571414947509766);
  const Series r_tail = where(use_a, r_tail_a, r_tail_b);
  const Series s_tail = where(use_a, s_tail_a, s_tail_b);
  Series y_tail = absx.square().mul(-1.0).sub(0.5625).add(r_tail.div(s_tail)).exp().div(absx);
  y_tail = where(neg, y_tail.mul(-1.0).add(2.0), y_tail);
  y_tail = where(x.lt(-6.0), const_like(2.0 - tiny), y_tail);
  y_tail = where(x.ge(28.0), const_like(tiny * tiny), y_tail);

  const Series small_mask = absx.lt(0.84375);
  const Series mid_mask = absx.ge(0.84375).logical_and(absx.lt(1.25));
  Series out = where(small_mask, y_small, where(mid_mask, y_mid, y_tail));
  out = where(inf_mask, where(neg, const_like(2.0), const_like(0.0)), out);
  out = where(nan_mask, x, out);
  return out;
}

Series stable_erfc_noncpu_(const Series& input) {
  const Series x = input.to(stable_special_work_dtype_(input));
  Series out = stable_erfc_piecewise_(x);
  // The piecewise form is NaN at infinity: erfc is 2 at -inf and 0 at +inf.
  const Series zero = pluss::codem::factory::zeros(x.sizes(), x.scalar_type()).to(x.platform());
  out = where(x.isinf(), where(x.lt(0.0), zero.add(2.0), zero), out);
  return dtype_of(input.scalar_type()).is_floating() ? out.to(input.scalar_type()) : out;  // integers give floating results
}

Series stable_erf_noncpu_(const Series& input) {
  const Series x = input.to(stable_special_work_dtype_(input));
  const Series nan_mask = x.isnan();
  const Series inf_mask = x.isinf();
  const Series neg = x.lt(0.0);
  const Series zero = pluss::codem::factory::zeros(x.sizes(), x.scalar_type()).to(x.platform());  // x * 0 is NaN at infinity
  const auto const_like = [&](double c) { return zero.add(c); };
  const Series erfc_abs = stable_erfc_piecewise_(x.abs());
  Series out = const_like(1.0).sub(erfc_abs);
  out = where(neg, out.neg(), out);
  out = where(inf_mask, where(neg, const_like(-1.0), const_like(1.0)), out);
  out = where(nan_mask, x, out);
  return dtype_of(input.scalar_type()).is_floating() ? out.to(input.scalar_type()) : out;
}

void require_mps_native_dispatch_supported_(std::string_view op) {
  // Explicit platform transfers are always available; dtype
  // casts without a native MPS kernel must fail loud like other data-plane ops,
  // so "Series::to(dtype)" is deliberately not exempt.
  if (op.rfind("Series::to(", 0) == 0 && op != "Series::to(dtype)") {
    return;
  }
  PLUSS_FAIL(pluss::codem::gpu_fallback::error_message("MPS", op));
}

void require_backend_dispatch_supported_(Platform platform, std::string_view op) {
  switch (platform) {
    case Platform::CPU:
      return;
    case Platform::MPS:
      require_mps_native_dispatch_supported_(op);
      return;
    case Platform::CUDA:
      if (!native::cuda::runtime_available()) {
        PLUSS_FAIL(
            std::string(op) +
            ": CUDA runtime unavailable (" +
            native::cuda::runtime_error_cstr() + ")");
      }
      // The host kernel's own read of the data reports the fallback; forbidding it fails here, by the operation's name.
      native::cuda::note_cpu_fallback(op);
      return;
    default:
      PLUSS_FAIL(std::string(op) + ": unsupported backend platform");
  }
}

void require_mps_support_or_policy_(bool supported, std::string_view op) {
  if (supported) {
    return;
  }
  require_mps_native_dispatch_supported_(op);
}

// Every operation without a GPU kernel comes through here, and is refused: the CPU route below is never taken.
template <class CpuRouteFn>
Series cuda_route_or_bridge_(std::string_view op, bool /*native_enabled*/, bool native_strict,
                             bool /*route_supported*/, CpuRouteFn&& cpu_route) {
  PLUSS_CHECK(!native_strict, std::string(op) + ": strict native CUDA route requested but kernel is unsupported");
  native::cuda::note_cpu_fallback(op);
  const native::cuda::HostScope scope;
  return cpu_route();
}

// The device kernel's result when it has one for these operands (an undefined Series when not); else the CPU route.
template <class DeviceFn, class CpuRouteFn>
Series cuda_device_or_bridge_(std::string_view op, DeviceFn&& device, CpuRouteFn&& cpu_route) {
  Series out = device();
  if (out.defined()) return out;
  return cuda_route_or_bridge_(op, true, false, false, cpu_route);
}

// The result dtype and argument rules of the CPU scatter_reduce, on the device.
Series cuda_scatter_reduce_(const Series& a, std::int64_t dim, const Series& index, const Series& src,
                            const std::string& reduce, bool include_self, bool has_initial, double initial) {
  using native::cuda::Reduce;
  PLUSS_CHECK(reduce == "sum" || reduce == "prod" || reduce == "mean" || reduce == "amax" || reduce == "amin",
              "scatter_reduce: unsupported reduce");
  const Reduce how = reduce == "sum"    ? Reduce::Sum
                     : reduce == "prod" ? Reduce::Prod
                     : reduce == "mean" ? Reduce::Mean
                     : reduce == "amax" ? Reduce::Max
                                        : Reduce::Min;
  const ScalarType dtype = promote_types(a.scalar_type(), src.scalar_type());
  Series out = a.detach().to(dtype).clone();
  PLUSS_CHECK(native::cuda::run_scatter_reduce(out, dim, index, src.detach().to(dtype), how, include_self,
                                               has_initial, initial),
              "scatter_reduce: no CUDA kernel for these operands");
  return out;
}

Series device_clamp_(const Series& a, double low, double high) {
  Series out = pluss::codem::factory::empty(a.sizes(), a.scalar_type(), Platform::CUDA);
  return native::cuda::run_clamp(a, low, high, out) ? out : pluss::series::undefined();
}

Series device_scatter_(const Series& a, std::int64_t dim, const Series& index, const Series& src, ScalarType dtype,
                       bool add) {
  Series out = a.to(dtype).clone();
  return native::cuda::run_scatter(out, dim, index.to(ScalarType::Int64), src.to(dtype), add)
             ? out
             : pluss::series::undefined();
}

} // namespace

Platform scoped_platform_or_cpu_() noexcept {
  if (g_platform_scope_stack.empty()) {
    return Platform::CPU;
  }
  return g_platform_scope_stack.back();
}


PlatformScope::PlatformScope(Platform p) noexcept {
  g_platform_scope_stack.push_back(p);
  active_ = true;
}

PlatformScope::~PlatformScope() {
  if (!active_) {
    return;
  }
  if (!g_platform_scope_stack.empty()) {
    g_platform_scope_stack.pop_back();
  }
}

void require_same_platform(const Series& a, const Series& b, std::string_view op) {
  if (!a.defined() || !b.defined()) {
    return;
  }
  if (a.platform() == b.platform()) {
    return;
  }
  PLUSS_FAIL(
      std::string(op) + ": expected all Series on same platform, got " +
      platform_name_(a.platform()) + " and " + platform_name_(b.platform()));
}

static std::vector<std::int64_t> broadcast_out_shape_(std::span<const std::int64_t> a,
                                                      std::span<const std::int64_t> b) {
  return SeriesIterator::broadcast_shape(a, b);
}

ScalarType promoted_binary_dtype_(native::cpu::BinaryOpId op, ScalarType a, ScalarType b) {
  ScalarType dt = promote_types(a, b);

  // Match tensor-style "true division" semantics: integer/bool division
  // promotes to floating output instead of truncating integer arithmetic.
  if (op == native::cpu::BinaryOpId::Div &&
      (dt == ScalarType::Bool || dtype_of(dt).is_integral())) {
    return ScalarType::Float64;
  }

  if (dt != ScalarType::Bool) {
    return dt;
  }

  // Keep bool-only multiplication as logical masking, but route other bool
  // arithmetic ops through numeric dtypes so mask formulas work without casts.
  switch (op) {
    case native::cpu::BinaryOpId::Add:
    case native::cpu::BinaryOpId::Sub:
      return ScalarType::Int64;
    case native::cpu::BinaryOpId::Div:
    case native::cpu::BinaryOpId::Pow:
      return ScalarType::Float32;
    default:
      return dt;
  }
}


static Series binary_op_(native::cpu::BinaryOpId op, const Series& a0, const Series& b0) {
  require_same_platform(a0, b0, "binary op");
  ScalarType dt = promoted_binary_dtype_(op, a0.scalar_type(), b0.scalar_type());
  Series a = (a0.scalar_type()==dt) ? a0 : a0.to(dt);
  Series b = (b0.scalar_type()==dt) ? b0 : b0.to(dt);
  auto out_shape = broadcast_out_shape_(a.sizes(), b.sizes());
  Series out = pluss::codem::factory::empty(out_shape, dt, a.platform());
  if (a.platform() == Platform::MPS) {
    if (native::mps::supports_binary(op, dt)) {
      const Series aa = a.is_contiguous() ? a : a.contiguous();
      const Series bb = b.is_contiguous() ? b : b.contiguous();
      native::mps::binary(op, aa, bb, out);
      return out;
    }
    const bool supports_f32 = mps_float32_fallback_valid_(dt) && native::mps::supports_binary(op, ScalarType::Float32);
    require_mps_support_or_policy_(supports_f32, "binary op");
    if (supports_f32) {
      const Series aa = a.to(ScalarType::Float32).contiguous();
      const Series bb = b.to(ScalarType::Float32).contiguous();
      Series out_f = pluss::codem::factory::empty(out_shape, ScalarType::Float32, a.platform());
      native::mps::binary(op, aa, bb, out_f);
      return out_f.to(dt);
    }
  }
  if (a.platform() == Platform::CUDA) {
    const bool native_enabled = native::cuda::native_elementwise_enabled();
    const bool native_strict = native::cuda::native_elementwise_strict();
    const bool route_supported = native::cuda::supports_binary_elementwise(a, b) &&
        (!dtype_of(dt).is_complex() || native::cuda::complex_op_supported(op));
    if (native_enabled && route_supported) {
      if (native::cuda::run_binary_elementwise(op, a, b, out)) {
        return out;
      }
      PLUSS_FAIL("binary op: native CUDA elementwise kernel launch failed");
    }
    return cuda_route_or_bridge_(
        "binary op",
        native_enabled,
        native_strict,
        route_supported,
        [&]() {
          const Series a_cpu = a.to(Platform::CPU).contiguous();
          const Series b_cpu = b.to(Platform::CPU).contiguous();
          Series out_cpu = pluss::codem::factory::empty(out_shape, dt, Platform::CPU);
          auto fn = native::cpu::lookup_binary(op, dt);
          PLUSS_CHECK(fn != nullptr, "binary kernel missing");
          fn(a_cpu, b_cpu, out_cpu);
          return out_cpu.to(Platform::CUDA);
        });
  }
  require_backend_dispatch_supported_(a.platform(), "binary op");
  auto fn = native::cpu::lookup_binary(op, dt);
  PLUSS_CHECK(fn != nullptr, "binary kernel missing");
  fn(a, b, out);
  return out;
}

static Series cmp_op_(native::cpu::BinaryOpId op, const Series& a0, const Series& b0) {
  require_same_platform(a0, b0, "comparison op");
  ScalarType dt = promote_types(a0.scalar_type(), b0.scalar_type());
  Series a = (a0.scalar_type()==dt) ? a0 : a0.to(dt);
  Series b = (b0.scalar_type()==dt) ? b0 : b0.to(dt);
  auto out_shape = broadcast_out_shape_(a.sizes(), b.sizes());
  Series out = pluss::codem::factory::empty(out_shape, ScalarType::Bool, a.platform());
  if (a.platform() == Platform::MPS) {
    if (native::mps::supports_binary(op, dt)) {
      const Series aa = a.is_contiguous() ? a : a.contiguous();
      const Series bb = b.is_contiguous() ? b : b.contiguous();
      native::mps::binary(op, aa, bb, out);
      return out;
    }
    const bool supports_f32 = mps_float32_fallback_valid_(a.scalar_type()) && mps_float32_fallback_valid_(b.scalar_type()) &&
                              native::mps::supports_binary(op, ScalarType::Float32);
    require_mps_support_or_policy_(supports_f32, "comparison op");
    if (supports_f32) {
      const Series aa = a.to(ScalarType::Float32).contiguous();
      const Series bb = b.to(ScalarType::Float32).contiguous();
      native::mps::binary(op, aa, bb, out);
      return out;
    }
  }
  if (a.platform() == Platform::CUDA) {
    const bool native_enabled = native::cuda::native_elementwise_enabled();
    const bool native_strict = native::cuda::native_elementwise_strict();
    const bool route_supported = native::cuda::supports_comparison_elementwise(a, b) &&
        (!dtype_of(dt).is_complex() || native::cuda::complex_op_supported(op));
    if (native_enabled && route_supported) {
      if (native::cuda::run_binary_elementwise(op, a, b, out)) {
        return out;
      }
      PLUSS_FAIL("comparison op: native CUDA elementwise kernel launch failed");
    }
    return cuda_route_or_bridge_(
        "comparison op",
        native_enabled,
        native_strict,
        route_supported,
        [&]() {
          const Series a_cpu = a.to(Platform::CPU).contiguous();
          const Series b_cpu = b.to(Platform::CPU).contiguous();
          Series out_cpu = pluss::codem::factory::empty(out_shape, ScalarType::Bool, Platform::CPU);
          auto fn = native::cpu::lookup_binary(op, dt);
          PLUSS_CHECK(fn != nullptr, "compare kernel missing");
          fn(a_cpu, b_cpu, out_cpu);
          return out_cpu.to(Platform::CUDA);
        });
  }
  require_backend_dispatch_supported_(a.platform(), "comparison op");
  auto fn = native::cpu::lookup_binary(op, dt);
  PLUSS_CHECK(fn != nullptr, "compare kernel missing");
  fn(a, b, out);
  return out;
}

static Series unary_op_(native::cpu::UnaryOpId op, const Series& a) {
  {
    using Id = native::cpu::UnaryOpId;
    const bool keeps_dtype = op == Id::Neg || op == Id::Abs || op == Id::Floor || op == Id::Ceil || op == Id::Round || op == Id::Trunc;
    if (!keeps_dtype && (a.scalar_type() == ScalarType::Bool || dtype_of(a.scalar_type()).is_integral())) {
      // Float-valued functions of an integer or boolean operand return the default float type (float32), as in ATen.
      return unary_op_(op, a.to(ScalarType::Float32));
    }
  }
  Series out = pluss::codem::factory::empty(a.sizes(), a.scalar_type(), a.platform());
  if (a.platform() == Platform::MPS) {
    if (native::mps::supports_unary(op, a.scalar_type())) {
      const Series aa = a.is_contiguous() ? a : a.contiguous();
      native::mps::unary(op, aa, out);
      return out;
    }
    const bool supports_f32 = mps_float32_fallback_valid_(a.scalar_type()) && native::mps::supports_unary(op, ScalarType::Float32);
    require_mps_support_or_policy_(supports_f32, "unary op");
    if (supports_f32) {
      const Series aa = a.to(ScalarType::Float32).contiguous();
      Series out_f = pluss::codem::factory::empty(a.sizes(), ScalarType::Float32, a.platform());
      native::mps::unary(op, aa, out_f);
      return out_f.to(a.scalar_type());
    }
  }
  if (a.platform() == Platform::CUDA) {
    const bool native_enabled = native::cuda::native_elementwise_enabled();
    const bool native_strict = native::cuda::native_elementwise_strict();
    const bool route_supported = native::cuda::supports_unary_elementwise(a);
    if (native_enabled && route_supported) {
      if (native::cuda::run_unary_elementwise(op, a, out)) {
        return out;
      }
      PLUSS_FAIL("unary op: native CUDA elementwise kernel launch failed");
    }
    return cuda_route_or_bridge_(
        "unary op",
        native_enabled,
        native_strict,
        route_supported,
        [&]() {
          const Series a_cpu = a.to(Platform::CPU).contiguous();
          Series out_cpu = pluss::codem::factory::empty(a.sizes(), a.scalar_type(), Platform::CPU);
          auto fn = native::cpu::lookup_unary(op, a.scalar_type());
          PLUSS_CHECK(fn != nullptr, "unary kernel missing");
          fn(a_cpu, out_cpu);
          return out_cpu.to(Platform::CUDA);
        });
  }
  require_backend_dispatch_supported_(a.platform(), "unary op");
  auto fn = native::cpu::lookup_unary(op, a.scalar_type());
  PLUSS_CHECK(fn != nullptr, "unary kernel missing");
  fn(a, out);
  return out;
}

bool cuda_unary_op_id_(std::string_view op_name, native::cpu::UnaryOpId& out) noexcept {
  if (op_name == "sqrt") out = native::cpu::UnaryOpId::Sqrt;
  else if (op_name == "exp") out = native::cpu::UnaryOpId::Exp;
  else if (op_name == "log") out = native::cpu::UnaryOpId::Log;
  else if (op_name == "sin") out = native::cpu::UnaryOpId::Sin;
  else if (op_name == "cos") out = native::cpu::UnaryOpId::Cos;
  else if (op_name == "tanh") out = native::cpu::UnaryOpId::Tanh;
  else if (op_name == "tan") out = native::cpu::UnaryOpId::Tan;
  else if (op_name == "asin") out = native::cpu::UnaryOpId::Asin;
  else if (op_name == "acos") out = native::cpu::UnaryOpId::Acos;
  else if (op_name == "atan") out = native::cpu::UnaryOpId::Atan;
  else if (op_name == "sinh") out = native::cpu::UnaryOpId::Sinh;
  else if (op_name == "cosh") out = native::cpu::UnaryOpId::Cosh;
  else if (op_name == "floor") out = native::cpu::UnaryOpId::Floor;
  else if (op_name == "ceil") out = native::cpu::UnaryOpId::Ceil;
  else if (op_name == "round") out = native::cpu::UnaryOpId::Round;
  else if (op_name == "trunc") out = native::cpu::UnaryOpId::Trunc;
  else if (op_name == "reciprocal") out = native::cpu::UnaryOpId::Reciprocal;
  else return false;
  return true;
}

template <typename CpuUnaryFn>
Series unary_cpu_with_platform_dispatch_policy_(
    const Series& a,
    std::string_view op_name,
    CpuUnaryFn cpu_fn,
    ScalarType out_scalar_type) {
  Series out = pluss::codem::factory::empty(a.sizes(), out_scalar_type, a.platform());
  if (a.platform() == Platform::CUDA) {
    const bool native_enabled = native::cuda::native_elementwise_enabled();
    const bool native_strict = native::cuda::native_elementwise_strict();
    native::cpu::UnaryOpId cuda_op{};
    const bool has_cuda_op = out_scalar_type == a.scalar_type() && cuda_unary_op_id_(op_name, cuda_op);
    const bool route_supported = has_cuda_op && native::cuda::supports_unary_elementwise(a);
    if (native_enabled && route_supported) {
      const Series aa = a.contiguous();
      Series native_out = pluss::codem::factory::empty(aa.sizes(), out_scalar_type, Platform::CUDA);
      if (native::cuda::run_unary_elementwise(cuda_op, aa, native_out)) {
        return native_out;
      }
      PLUSS_FAIL(std::string(op_name) + ": native CUDA unary kernel launch failed");
    }
    return cuda_route_or_bridge_(
        op_name,
        native_enabled,
        native_strict,
        route_supported,
        [&]() {
          const Series cpu = a.to(Platform::CPU).contiguous();
          Series out_cpu = pluss::codem::factory::empty(cpu.sizes(), out_scalar_type, Platform::CPU);
          cpu_fn(cpu, out_cpu);
          return out_cpu.to(Platform::CUDA);
        });
  }
  require_backend_dispatch_supported_(a.platform(), op_name);
  cpu_fn(a, out);
  return out;
}

// Operations whose result is floating point even for an integer or boolean operand (torch's int-to-float promotion: the result is
// the default float type, float32).
static bool promotes_integral_to_float_(std::string_view op_name) {
  static const std::unordered_set<std::string_view> names = {
      "acos", "acosh", "asin", "asinh", "atan", "atanh", "cos", "cosh", "deg2rad", "digamma", "erf", "erfc", "erfinv", "exp", "exp2",
      "expm1", "i0", "lgamma", "log", "log10", "log1p", "log2", "rad2deg", "reciprocal", "rsqrt", "sigmoid", "sin", "sinc", "sinh",
      "sqrt", "tan", "tanh"};
  return names.count(op_name) != 0;
}

template <typename CpuUnaryFn>
Series unary_cpu_with_platform_dispatch_policy_(const Series& a, std::string_view op_name, CpuUnaryFn cpu_fn) {
  const ScalarType st = a.scalar_type();
  const bool integral_or_bool = st == ScalarType::Bool || a.dtype().is_integral();
  if (integral_or_bool && promotes_integral_to_float_(op_name)) {
    const Series promoted = a.to(ScalarType::Float32);
    return unary_cpu_with_platform_dispatch_policy_(promoted, op_name, cpu_fn, ScalarType::Float32);
  }
  return unary_cpu_with_platform_dispatch_policy_(a, op_name, cpu_fn, st);
}

static bool same_shape_(const Series& a, const Series& b) {
  if (!a.defined() || !b.defined()) return false;
  return a.sizes().size() == b.sizes().size() &&
         std::equal(a.sizes().begin(), a.sizes().end(), b.sizes().begin());
}

static Series reduce_broadcasted_sensitivity_to_like_(const Series& sens, const Series& like, const char* op) {
  if (same_shape_(sens, like)) return sens;
  if (like.numel() == 1) {
    Series total = sens.sum();
    if (!same_shape_(total, like)) {
      total = total.reshape(std::vector<std::int64_t>(like.sizes().begin(), like.sizes().end()));
    }
    return total;
  }

  std::vector<std::int64_t> sens_shape(sens.sizes().begin(), sens.sizes().end());
  std::vector<std::int64_t> like_shape(like.sizes().begin(), like.sizes().end());
  if (sens_shape.size() < like_shape.size()) {
    PLUSS_FAIL(std::string(op) + ": unsupported sensitivity reduction rank mismatch");
  }

  const std::size_t prefix = sens_shape.size() - like_shape.size();
  std::vector<std::int64_t> aligned_like(sens_shape.size(), 1);
  for (std::size_t i = 0; i < like_shape.size(); ++i) {
    aligned_like[prefix + i] = like_shape[i];
  }

  Series out = sens;
  for (std::size_t i = 0; i < sens_shape.size(); ++i) {
    const auto sd = sens_shape[i];
    const auto ld = aligned_like[i];
    if (sd == ld) continue;
    if (ld != 1) {
      PLUSS_FAIL(std::string(op) + ": unsupported sensitivity reduction for non-broadcasted dims");
    }
    out = out.sum(static_cast<std::int64_t>(i), /*keepdim=*/true);
  }

  if (!same_shape_(out, like)) {
    out = out.reshape(like_shape);
  }
  return out;
}

// True when maybe_link_binary_op_ below would record the operation. Callers test it first so that nothing is built (the
// saved output and the two rule closures copy several Series) for an operation that is not recorded: every operation
// run by a reverse pass, and every operation on untracked values.
static inline bool binary_link_wanted_(const Series& a, const Series& b) {
  return series_tape::recording_enabled() && (series_tape::tracks_slope(a) || series_tape::tracks_slope(b));
}

// `lhs_rule` produces the gradient w.r.t. `a` and runs only when `a` tracks
// slope; `rhs_rule` produces the gradient w.r.t. `b` and runs only when `b`
// tracks slope. The `*_reads_*` flags say which operand's *data* each rule
// actually consumes (default: assume both, i.e. guard conservatively). A parent
// is version-checked only when some rule that will run reads its data -- so
// `z = y * c; y.add_(k); z.backward()` is allowed when `c` is a constant.
static void maybe_link_binary_op_(
    const Series& out,
    const Series& a,
    const Series& b,
    const char* op,
    std::function<Series(const Series&)> lhs_rule,
    std::function<Series(const Series&)> rhs_rule,
    bool lhs_rule_reads_a = true,
    bool lhs_rule_reads_b = true,
    bool rhs_rule_reads_a = true,
    bool rhs_rule_reads_b = true) {
  if (!series_tape::recording_enabled()) return;
  const bool ta = series_tape::tracks_slope(a);
  const bool tb = series_tape::tracks_slope(b);
  if (!ta && !tb) return;

  auto link = std::make_shared<series_tape::SourceLink>();
  link->op_name = op;
  link->parents = {a, b};
  link->higher_order_support = series_tape::HigherOrderSupport::Traceable;
  link->parent_data_guarded = {
      (ta && lhs_rule_reads_a) || (tb && rhs_rule_reads_a),
      (ta && lhs_rule_reads_b) || (tb && rhs_rule_reads_b),
  };
  link->propagate = [a, b, ta, tb, op, lhs_rule = std::move(lhs_rule), rhs_rule = std::move(rhs_rule)](const Series& out_sens) {
    if (ta) {
      const Series ga = reduce_broadcasted_sensitivity_to_like_(lhs_rule(out_sens), a, op);
      series_tape::accumulate_sensitivity(a, ga);
    }
    if (tb) {
      const Series gb = reduce_broadcasted_sensitivity_to_like_(rhs_rule(out_sens), b, op);
      series_tape::accumulate_sensitivity(b, gb);
    }
  };
  series_tape::bind_source_link(out, std::move(link));
}

static void maybe_link_unary_op_(
    const Series& out,
    const Series& a,
    const char* op,
    std::function<Series(const Series&)> rule,
    series_tape::HigherOrderSupport higher_order_support =
        series_tape::HigherOrderSupport::Traceable) {
  if (!series_tape::recording_enabled()) return;
  if (!series_tape::tracks_slope(a)) return;

  auto link = std::make_shared<series_tape::SourceLink>();
  link->op_name = op ? op : "unary";
  link->parents = {a};
  link->higher_order_support = higher_order_support;
  link->propagate = [a, rule = std::move(rule)](const Series& out_sens) {
    series_tape::accumulate_sensitivity(a, rule(out_sens));
  };
  series_tape::bind_source_link(out, std::move(link));
}

static void maybe_link_unary_op_(
    const Series& out,
    const Series& a,
    std::function<Series(const Series&)> rule) {
  maybe_link_unary_op_(out, a, "unary", std::move(rule));
}

static void maybe_link_where_op_(const Series& out, const Series& cond, const Series& a, const Series& b) {
  if (!series_tape::recording_enabled()) return;
  const bool ta = series_tape::tracks_slope(a);
  const bool tb = series_tape::tracks_slope(b);
  if (!ta && !tb) return;
  auto link = std::make_shared<series_tape::SourceLink>();
  link->op_name = "where";
  link->parents = {a, b};
  link->higher_order_support = series_tape::HigherOrderSupport::Traceable;
  link->propagate = [cond, a, b, ta, tb](const Series& out_sens) {
    const Series mask = (cond.scalar_type() == ScalarType::Bool ? cond : cond.to(ScalarType::Bool))
                            .expand(out_sens.sizes(), true);
    Series sens = out_sens;
    const Series zero = sens.mul(0.0);
    if (ta) {
      Series ga = where(mask, sens, zero);
      ga = reduce_broadcasted_sensitivity_to_like_(ga, a, "where");
      if (ga.scalar_type() != a.scalar_type()) ga = ga.to(a.scalar_type());
      if (ga.platform() != a.platform()) ga = ga.to(a.platform());
      series_tape::accumulate_sensitivity(a, ga);
    }
    if (tb) {
      Series gb = where(mask, zero, sens);
      gb = reduce_broadcasted_sensitivity_to_like_(gb, b, "where");
      if (gb.scalar_type() != b.scalar_type()) gb = gb.to(b.scalar_type());
      if (gb.platform() != b.platform()) gb = gb.to(b.platform());
      series_tape::accumulate_sensitivity(b, gb);
    }
  };
  series_tape::bind_source_link(out, std::move(link));
}

static void maybe_link_transport_op_(const Series& out, const Series& input, std::string op_name) {
  if (!series_tape::recording_enabled() || !series_tape::tracks_slope(input)) return;
  auto link = std::make_shared<series_tape::SourceLink>();
  link->op_name = std::move(op_name);
  link->parents = {input};
  link->higher_order_support = series_tape::HigherOrderSupport::Traceable;
  link->propagate = [input](const Series& out_sens) {
    Series grad = reduce_broadcasted_sensitivity_to_like_(out_sens, input, "transport");
    if (grad.scalar_type() != input.scalar_type()) grad = grad.to(input.scalar_type());
    if (input.platform() == Platform::CUDA && grad.platform() == Platform::CUDA && grad.device_index() != input.device_index()) {
      grad = grad.to(Platform::CUDA, input.device_index());  // the gradient goes back to the device the input lives on
    } else if (grad.platform() != input.platform()) {
      grad = grad.to(input.platform());
    }
    series_tape::accumulate_sensitivity(input, grad);
  };
  series_tape::bind_source_link(out, std::move(link));
}

static void maybe_link_alias_lineage_(const Series& out, const Series& input, const char* op_name) {
  if (!series_tape::recording_enabled()) return;
  if (!out.defined() || !input.defined()) return;
  if (out.storage().handle().get() != input.storage().handle().get()) return;
  if (series_tape::source_link(out)) return;

  auto link = std::make_shared<series_tape::SourceLink>();
  link->op_name = op_name ? op_name : "alias";
  link->parents = {input};
  // Alias lineage metadata only; propagation is attached when/if this alias
  // becomes tracked by later mutating ops (e.g. copy_ on a view).
  series_tape::bind_alias_link(out, std::move(link));
}

static Series i64_index_vector_on_(std::span<const std::int64_t> values, Platform platform) {
  const std::array<std::int64_t, 1> shape{{static_cast<std::int64_t>(values.size())}};
  Series out = pluss::codem::factory::empty(std::span<const std::int64_t>(shape.data(), shape.size()), ScalarType::Int64,
                                            Platform::CPU);
  auto* ptr = reinterpret_cast<std::int64_t*>(out.raw_mutable_data());
  for (std::int64_t i = 0; i < static_cast<std::int64_t>(values.size()); ++i) {
    ptr[i] = values[static_cast<std::size_t>(i)];
  }
  return out.to(platform);
}

// The rank-0 constant the Series member arithmetic builds for a double operand (as scalar_to_series_ below).
static inline Series bw_scalar_(double v, ScalarType dt, Platform platform) {
  ScalarType use = scalar_operand_dtype(dt, v);
  if (use == ScalarType::Bool) use = ScalarType::Float32;
  return pluss::codem::factory::full({}, v, use).to(platform);
}

// Arithmetic used by the reverse rules. Each does what the Series member of the same name does -- the platform scope, the
// platform check and then the operation itself -- but calls the operation directly instead of looking it up by name
// through the compat layer on every use, which dominated the cost of a reverse pass over many small operations.
static inline Series bw_mul(const Series& a, const Series& b) {
  PlatformScope scope(a.platform());
  require_same_platform(a, b, "mul");
  return mul(a, b);
}
static inline Series bw_div(const Series& a, const Series& b) {
  PlatformScope scope(a.platform());
  require_same_platform(a, b, "div");
  return div(a, b);
}
static inline Series bw_add(const Series& a, const Series& b) {
  PlatformScope scope(a.platform());
  require_same_platform(a, b, "add");
  return add(a, b);
}
static inline Series bw_sub(const Series& a, const Series& b) {
  PlatformScope scope(a.platform());
  require_same_platform(a, b, "sub");
  return sub(a, b);
}
static inline Series bw_mul(const Series& a, double s) { return bw_mul(a, bw_scalar_(s, a.scalar_type(), a.platform())); }
static inline Series bw_div(const Series& a, double s) { return bw_div(a, bw_scalar_(s, a.scalar_type(), a.platform())); }
static inline Series bw_add(const Series& a, double s) { return bw_add(a, bw_scalar_(s, a.scalar_type(), a.platform())); }
static inline Series bw_sub(const Series& a, double s) { return bw_sub(a, bw_scalar_(s, a.scalar_type(), a.platform())); }
static inline Series bw_neg(const Series& a) {
  PlatformScope scope(a.platform());
  return neg(a);
}
static inline Series bw_square(const Series& a) {
  PlatformScope scope(a.platform());
  return square(a);
}
// exp and sqrt of an integer or boolean give the default float type, as through the member.
static inline Series bw_floating_(const Series& a) {
  return (a.scalar_type() == ScalarType::Bool || dtype_of(a.scalar_type()).is_integral()) ? a.to(ScalarType::Float32) : a;
}
static inline Series bw_exp(const Series& a) {
  PlatformScope scope(a.platform());
  return exp(bw_floating_(a));
}
static inline Series bw_sqrt(const Series& a) {
  PlatformScope scope(a.platform());
  return sqrt(bw_floating_(a));
}

static Series conjugate_if_complex_(const Series& x);
static Series mul_backward_product_(const Series& lhs, const Series& rhs);
static Series div_lhs_backward_(const Series& out_sens, const Series& rhs);
static Series div_rhs_backward_(const Series& out_sens, const Series& lhs, const Series& rhs);
static Series pow_lhs_backward_(const Series& out_sens, const Series& lhs, const Series& rhs);
static Series pow_rhs_backward_(
    const Series& out_sens,
    const Series& lhs,
    const Series& rhs,
    const Series& output);
static Series maximum_lhs_backward_(const Series& out_sens, const Series& lhs, const Series& rhs);
static Series prod_dim_backward_(const Series& grad_out, const Series& input, ::std::int64_t dim, bool keepdim);
static Series maximum_rhs_backward_(const Series& out_sens, const Series& lhs, const Series& rhs);
static Series minimum_lhs_backward_(const Series& out_sens, const Series& lhs, const Series& rhs);
static Series minimum_rhs_backward_(const Series& out_sens, const Series& lhs, const Series& rhs);

#include "CodeM/generated/SeriesAutodiffBinaryReverseGen.h"

namespace autodiff_binary = generated::autodiff_binary;

// maybe_link_binary_op_ for the primitive rules of the generated table that do not read the operation's output (every
// one but pow): the operands and the rule are held once, by the one propagate closure, instead of a saved output and two
// rule closures that each copy both operands. The gradients are those of maybe_link_binary_op_ with the same rules.
static void maybe_link_binary_rule_(
    const Series& out,
    const Series& a,
    const Series& b,
    const char* op,
    autodiff_binary::Rule rule,
    bool lhs_rule_reads_a = true,
    bool lhs_rule_reads_b = true,
    bool rhs_rule_reads_a = true,
    bool rhs_rule_reads_b = true) {
  if (!series_tape::recording_enabled()) return;
  const bool ta = series_tape::tracks_slope(a);
  const bool tb = series_tape::tracks_slope(b);
  if (!ta && !tb) return;

  auto link = std::make_shared<series_tape::SourceLink>();
  link->op_name = op;
  link->parents = {a, b};
  link->higher_order_support = series_tape::HigherOrderSupport::Traceable;
  link->parent_data_guarded = {
      (ta && lhs_rule_reads_a) || (tb && rhs_rule_reads_a),
      (ta && lhs_rule_reads_b) || (tb && rhs_rule_reads_b),
  };
  link->propagate = [a, b, ta, tb, op, rule](const Series& out_sens) {
    const Series unused_output = pluss::series::undefined();
    if (ta) {
      const Series ga = reduce_broadcasted_sensitivity_to_like_(
          autodiff_binary::apply_lhs(rule, out_sens, a, b, unused_output), a, op);
      series_tape::accumulate_sensitivity(a, ga);
    }
    if (tb) {
      const Series gb = reduce_broadcasted_sensitivity_to_like_(
          autodiff_binary::apply_rhs(rule, out_sens, a, b, unused_output), b, op);
      series_tape::accumulate_sensitivity(b, gb);
    }
  };
  series_tape::bind_source_link(out, std::move(link));
}

Series add(const Series& a, const Series& b) {
  const auto out_dt = promoted_binary_dtype_(native::cpu::BinaryOpId::Add, a.scalar_type(), b.scalar_type());
  auto aa = (a.scalar_type() == out_dt) ? a : a.to(out_dt);
  auto bb = (b.scalar_type() == out_dt) ? b : b.to(out_dt);
  auto out = binary_op_(native::cpu::BinaryOpId::Add, aa, bb);
  if (binary_link_wanted_(a, b)) maybe_link_binary_rule_(
      out, a, b, "add", autodiff_binary::Rule::Add,
      /*lhs_reads_a=*/false, /*lhs_reads_b=*/false,
      /*rhs_reads_a=*/false, /*rhs_reads_b=*/false);
  return out;
}

Series sub(const Series& a, const Series& b) {
  const auto out_dt = promoted_binary_dtype_(native::cpu::BinaryOpId::Sub, a.scalar_type(), b.scalar_type());
  auto aa = (a.scalar_type() == out_dt) ? a : a.to(out_dt);
  auto bb = (b.scalar_type() == out_dt) ? b : b.to(out_dt);
  auto out = binary_op_(native::cpu::BinaryOpId::Sub, aa, bb);
  if (binary_link_wanted_(a, b)) maybe_link_binary_rule_(
      out, a, b, "sub", autodiff_binary::Rule::Sub,
      /*lhs_reads_a=*/false, /*lhs_reads_b=*/false,
      /*rhs_reads_a=*/false, /*rhs_reads_b=*/false);
  return out;
}

static bool complex_scalar_type_(ScalarType st) noexcept {
  return st == ScalarType::Complex64 || st == ScalarType::Complex128;
}

static Series conjugate_if_complex_(const Series& x) {
  return complex_scalar_type_(x.scalar_type()) ? conj(x) : x;
}

static Series complex_from_parts_(const Series& real_part, const Series& imag_part, ScalarType out_dt) {
  PLUSS_CHECK(
      out_dt == ScalarType::Complex64 || out_dt == ScalarType::Complex128,
      "complex_from_parts: output dtype must be complex");
  require_same_platform(real_part, imag_part, "complex_from_parts");
  PLUSS_CHECK(same_shape_(real_part, imag_part), "complex_from_parts: real/imag shape mismatch");

  if (real_part.platform() == Platform::MPS) {
    PLUSS_CHECK(out_dt == ScalarType::Complex64, "complex_from_parts: MPS supports complex64 output");
    Series rr = real_part.to(ScalarType::Float32).contiguous();
    Series ii = imag_part.to(ScalarType::Float32).contiguous();
    Series out = pluss::codem::factory::empty(real_part.sizes(), ScalarType::Complex64, Platform::MPS);
    native::mps::complex_from_parts(rr, ii, out);
    return out;
  }

  if (real_part.platform() == Platform::CUDA) {
    const ScalarType part = out_dt == ScalarType::Complex64 ? ScalarType::Float32 : ScalarType::Float64;
    Series out = pluss::codem::factory::empty(real_part.sizes(), out_dt, Platform::CUDA);
    PLUSS_CHECK(native::cuda::run_complex_factory(real_part.to(part).contiguous(), imag_part.to(part).contiguous(), out),
                "complex_from_parts: CUDA kernel failed");
    return out;
  }

  if (real_part.platform() != Platform::CPU) {
    require_backend_dispatch_supported_(real_part.platform(), "complex_from_parts");
  }

  if (out_dt == ScalarType::Complex64) {
    Series rr = real_part.to(ScalarType::Float32).contiguous();
    Series ii = imag_part.to(ScalarType::Float32).contiguous();
    Series out = pluss::codem::factory::empty(real_part.sizes(), ScalarType::Complex64, Platform::CPU);
    const auto* rp = reinterpret_cast<const float*>(rr.raw_data());
    const auto* ip = reinterpret_cast<const float*>(ii.raw_data());
    auto* op = reinterpret_cast<Complex64*>(out.raw_data());
    for (std::int64_t i = 0; i < out.numel(); ++i) op[i] = Complex64(rp[i], ip[i]);
    return out;
  }

  Series rr = real_part.to(ScalarType::Float64).contiguous();
  Series ii = imag_part.to(ScalarType::Float64).contiguous();
  Series out = pluss::codem::factory::empty(real_part.sizes(), ScalarType::Complex128, Platform::CPU);
  const auto* rp = reinterpret_cast<const double*>(rr.raw_data());
  const auto* ip = reinterpret_cast<const double*>(ii.raw_data());
  auto* op = reinterpret_cast<Complex128*>(out.raw_data());
  for (std::int64_t i = 0; i < out.numel(); ++i) op[i] = Complex128(rp[i], ip[i]);
  return out;
}

static Series complex_real_lift_(const Series& real_part, ScalarType out_dt) {
  return complex_from_parts_(real_part, real_part.mul(0.0), out_dt);
}

static Series complex_imag_lift_(const Series& imag_part, ScalarType out_dt) {
  return complex_from_parts_(imag_part.mul(0.0), imag_part, out_dt);
}

Series complex_from_parts(const Series& real_part, const Series& imag_part, ScalarType out_dt) {
  Series out = complex_from_parts_(real_part, imag_part, out_dt);
  maybe_link_binary_op_(
      out, real_part, imag_part, "complex",
      [](const Series& g) { return real(g); },
      [](const Series& g) { return imag(g); },
      /*lhs_reads_a=*/false, /*lhs_reads_b=*/false,
      /*rhs_reads_a=*/false, /*rhs_reads_b=*/false);
  return out;
}

static Series complex_abs_backward_(const Series& out_sens, const Series& input) {
  const Series mag = abs(input);
  const Series zero_real = mag.mul(0.0);
  const Series denom = complex_from_parts_(mag, zero_real, input.scalar_type());
  const Series grad = complex_real_lift_(out_sens, input.scalar_type()).mul(input).div(denom);
  const Series zero_complex = complex_from_parts_(zero_real, zero_real, input.scalar_type());
  return where(eq(input, zero_complex), zero_complex, grad);
}

static Series complex_angle_backward_(const Series& out_sens, const Series& input) {
  const Series mag = abs(input);
  const Series mag2 = mag.mul(mag);
  const Series zero_real = mag2.mul(0.0);
  const Series denom = complex_from_parts_(mag2, zero_real, input.scalar_type());
  const Series i_grad = complex_imag_lift_(out_sens, input.scalar_type());
  const Series grad = i_grad.mul(input).div(denom);
  const Series zero_complex = complex_from_parts_(zero_real, zero_real, input.scalar_type());
  return where(eq(input, zero_complex), zero_complex, grad);
}

static Series mul_backward_product_(const Series& lhs, const Series& rhs) {
  require_same_platform(lhs, rhs, "mul(backprop)");
  return bw_mul(lhs, rhs);
}

static Series div_lhs_backward_(const Series& out_sens, const Series& rhs) {
  return bw_div(out_sens, conjugate_if_complex_(rhs));
}

static Series div_rhs_backward_(
    const Series& out_sens,
    const Series& lhs,
    const Series& rhs) {
  const Series conjugate_rhs = conjugate_if_complex_(rhs);
  return bw_neg(bw_div(bw_mul(out_sens, conjugate_if_complex_(lhs)), bw_mul(conjugate_rhs, conjugate_rhs)));
}

static Series pow_lhs_backward_(
    const Series& out_sens,
    const Series& lhs,
    const Series& rhs) {
  const Series zero = pluss::codem::factory::zeros({}, out_sens.scalar_type()).to(out_sens.platform());
  const Series one = pluss::codem::factory::ones({}, rhs.scalar_type()).to(rhs.platform());
  const Series derivative = conjugate_if_complex_(bw_mul(rhs, pow(lhs, bw_sub(rhs, one))));
  return where(rhs.eq(0.0), zero, out_sens.mul(derivative));
}

static Series pow_rhs_backward_(
    const Series& out_sens,
    const Series& lhs,
    const Series& rhs,
    const Series& output) {
  const Series zero = pluss::codem::factory::zeros({}, out_sens.scalar_type()).to(out_sens.platform());
  const Series derivative = conjugate_if_complex_(bw_mul(output, log(lhs)));
  const Series nonnegative_real_exp = complex_scalar_type_(rhs.scalar_type())
      ? logical_and(imag(rhs).eq(0.0), real(rhs).ge(0.0))
      : rhs.ge(0.0);
  const Series zero_base_nonnegative_exp = logical_and(lhs.eq(0.0), nonnegative_real_exp);
  return bw_mul(out_sens, where(zero_base_nonnegative_exp, zero, derivative));
}

static Series extrema_backward_(
    const Series& out_sens,
    const Series& lhs,
    const Series& rhs,
    bool choose_greater,
    bool lhs_slot) {
  const Series half = pluss::codem::factory::full({}, 0.5, out_sens.scalar_type()).to(out_sens.platform());
  const Series one = pluss::codem::factory::ones({}, out_sens.scalar_type()).to(out_sens.platform());
  const Series zero = pluss::codem::factory::zeros({}, out_sens.scalar_type()).to(out_sens.platform());
  const Series loses = choose_greater
      ? (lhs_slot ? lt(lhs, rhs) : gt(lhs, rhs))
      : (lhs_slot ? gt(lhs, rhs) : lt(lhs, rhs));
  const Series weight = where(loses, zero, where(eq(lhs, rhs), half, one));
  return mul(out_sens, weight);
}

static Series maximum_lhs_backward_(const Series& out_sens, const Series& lhs, const Series& rhs) {
  return extrema_backward_(out_sens, lhs, rhs, /*choose_greater=*/true, /*lhs_slot=*/true);
}

static Series maximum_rhs_backward_(const Series& out_sens, const Series& lhs, const Series& rhs) {
  return extrema_backward_(out_sens, lhs, rhs, /*choose_greater=*/true, /*lhs_slot=*/false);
}

static Series minimum_lhs_backward_(const Series& out_sens, const Series& lhs, const Series& rhs) {
  return extrema_backward_(out_sens, lhs, rhs, /*choose_greater=*/false, /*lhs_slot=*/true);
}

static Series minimum_rhs_backward_(const Series& out_sens, const Series& lhs, const Series& rhs) {
  return extrema_backward_(out_sens, lhs, rhs, /*choose_greater=*/false, /*lhs_slot=*/false);
}

Series mul(const Series& a, const Series& b) {
  const auto out_dt = promoted_binary_dtype_(native::cpu::BinaryOpId::Mul, a.scalar_type(), b.scalar_type());
  auto aa = (a.scalar_type() == out_dt) ? a : a.to(out_dt);
  auto bb = (b.scalar_type() == out_dt) ? b : b.to(out_dt);
  auto out = binary_op_(native::cpu::BinaryOpId::Mul, aa, bb);
  if (binary_link_wanted_(a, b)) maybe_link_binary_rule_(
      out, a, b, "mul", autodiff_binary::Rule::Mul,
      // d/da reads b; d/db reads a.
      /*lhs_reads_a=*/false, /*lhs_reads_b=*/true,
      /*rhs_reads_a=*/true, /*rhs_reads_b=*/false);
  return out;
}
Series div(const Series& a, const Series& b) {
  auto out_dt = promoted_binary_dtype_(native::cpu::BinaryOpId::Div, a.scalar_type(), b.scalar_type());
  // MPS has no float64: true division of integers lands in float32 there.
  if (a.platform() == Platform::MPS && out_dt == ScalarType::Float64 && a.scalar_type() != ScalarType::Float64 &&
      b.scalar_type() != ScalarType::Float64) {
    out_dt = ScalarType::Float32;
  }
  auto aa = (a.scalar_type() == out_dt) ? a : a.to(out_dt);
  auto bb = (b.scalar_type() == out_dt) ? b : b.to(out_dt);
  auto out = binary_op_(native::cpu::BinaryOpId::Div, aa, bb);
  if (binary_link_wanted_(a, b)) maybe_link_binary_rule_(
      out, a, b, "div", autodiff_binary::Rule::Div,
      // d/da reads b; d/db reads a and b.
      /*lhs_reads_a=*/false, /*lhs_reads_b=*/true,
      /*rhs_reads_a=*/true, /*rhs_reads_b=*/true);
  return out;
}
static Series scalar_like_(const Series& a, double s);
Series pow(const Series& a, const Series& b) {
  if (a.scalar_type() == b.scalar_type() && cpu_fp8(a))
    return pow(a.to(ScalarType::Float32), b.to(ScalarType::Float32));
  const bool base_is_int = dtype_of(a.scalar_type()).is_integral();
  const bool exp_is_int = dtype_of(b.scalar_type()).is_integral();
  const bool exp_is_signed_int =
      b.scalar_type() == ScalarType::Int8 ||
      b.scalar_type() == ScalarType::Int16 ||
      b.scalar_type() == ScalarType::Int32 ||
      b.scalar_type() == ScalarType::Int64;

  // Integer base and exponent stay integral whatever the exponent values: the dtype never depends on the data.
  const bool needs_fractional_promotion = false;
  (void)base_is_int; (void)exp_is_int; (void)exp_is_signed_int;

  const bool on_mps = a.platform() == Platform::MPS;
  ScalarType out_dt = needs_fractional_promotion
                          ? (on_mps ? ScalarType::Float32 : ScalarType::Float64)
                          : promoted_binary_dtype_(native::cpu::BinaryOpId::Pow, a.scalar_type(), b.scalar_type());
  auto aa = (a.scalar_type() == out_dt) ? a : a.to(out_dt);
  auto bb = (b.scalar_type() == out_dt) ? b : b.to(out_dt);
  Series out = pluss::series::undefined();
  if (on_mps && is_int_value_dtype_(out_dt)) {
    // Exact integer power by repeated squaring on exact integer ops: the exponent is halved with the native truncating
    // divide and its low bit read from e - 2 * (e / 2), so any int32/int64 exponent is exact.
    const Series base0 = add(aa, mul(bb, scalar_like_(bb, 0.0)));
    Series e = add(bb, mul(aa, scalar_like_(aa, 0.0)));
    Series base = base0;
    Series res = add(mul(base0, scalar_like_(base0, 0.0)), scalar_like_(base0, 1.0));
    const Series two = scalar_like_(e, 2.0);
    const Series zero = scalar_like_(e, 0.0);
    while (gt(e, zero).any().item<bool>()) {
      const Series next = mps_int_truncating_divide(e, two);
      const Series bit = gt(sub(e, mul(next, two)), zero);
      res = where(bit, mul(res, base), res);
      base = mul(base, base);
      e = next;
    }
    // A negative exponent truncates to 0, except for bases 1 and -1 (the CPU rule).
    const Series e0 = add(bb, mul(aa, scalar_like_(aa, 0.0)));
    const Series negative = lt(e0, zero);
    if (negative.any().item<bool>()) {
      const Series one = add(mul(base0, scalar_like_(base0, 0.0)), scalar_like_(base0, 1.0));
      const Series odd = ne(sub(e0, mul(mps_int_truncating_divide(e0, two), two)), zero);
      const Series minus = eq(base0, scalar_like_(base0, -1.0));
      const Series reciprocal = where(eq(base0, one), one,
                                      where(minus, where(odd, base0, one), mul(base0, scalar_like_(base0, 0.0))));
      res = where(negative, reciprocal, res);
    }
    out = res;
  } else {
    out = binary_op_(native::cpu::BinaryOpId::Pow, aa, bb);
  }
  if (binary_link_wanted_(a, b)) maybe_link_binary_op_(
      out, a, b, "pow",
      [a, b, out = series_tape::SavedOutput(out)](const Series& g) {
        return autodiff_binary::apply_lhs(autodiff_binary::Rule::Pow, g, a, b, out);
      },
      [a, b, out = series_tape::SavedOutput(out)](const Series& g) {
        return autodiff_binary::apply_rhs(autodiff_binary::Rule::Pow, g, a, b, out);
      });
  return out;
}

// Rank-0 constant: broadcasts against anything without changing the other
// operand's rank (a shape-[1] constant would promote a 0-d operand to rank 1).
static Series scalar_like_(const Series& a, double s) {
  return pluss::codem::factory::full(
      std::span<const std::int64_t>{},
      s,
      scalar_operand_dtype(a.scalar_type(), s),
      a.platform());
}

static Series generated_tanh_sensitivity_(const Series& out_sens, const Series& input) {
  const Series one = scalar_like_(input, 1.0);
  const Series y = tanh(input);
  return bw_mul(out_sens, conjugate_if_complex_(sub(one, mul(y, y))));
}

static Series generated_sigmoid_sensitivity_(const Series& out_sens, const Series& input) {
  const Series one = scalar_like_(input, 1.0);
  const Series y = sigmoid(input);
  return mul(out_sens, conjugate_if_complex_(mul(y, sub(one, y))));
}

#include "CodeM/generated/SeriesAutodiffUnaryReverseGen.h"

namespace autodiff_unary = generated::autodiff_unary;

static void maybe_link_unary_rule_(
    const Series& out,
    const Series& a,
    const char* op,
    autodiff_unary::Rule rule) {
  if (!series_tape::recording_enabled() || !series_tape::tracks_slope(a)) return;
  maybe_link_unary_op_(out, a, op, [a, out = series_tape::SavedOutput(out), rule](const Series& out_sens) {
    // First-order gradient of tanh or sigmoid on a device: one kernel from the saved output, where the general rule
    // recomputes the function and takes five more. A gradient that is itself recorded takes the general rule.
    if ((rule == autodiff_unary::Rule::Tanh || rule == autodiff_unary::Rule::Sigmoid) && a.platform() == Platform::CUDA &&
        !series_tape::recording_enabled() && out_sens.platform() == Platform::CUDA && out_sens.scalar_type() == a.scalar_type() &&
        out_sens.sizes() == a.sizes()) {
      const Series y = Series(out).contiguous();
      const Series g = out_sens.contiguous();
      Series fused = pluss::series::undefined();
      if (pluss::codem::cuda_activation_backward(rule == autodiff_unary::Rule::Tanh, g, y, fused)) return fused;
    }
    return autodiff_unary::apply(rule, out_sens, a, out);
  });
}

Series add(const Series& a, double s) { return add(a, scalar_like_(a, s)); }
Series sub(const Series& a, double s) { return sub(a, scalar_like_(a, s)); }
Series mul(const Series& a, double s) { return mul(a, scalar_like_(a, s)); }
Series div(const Series& a, double s) { return div(a, scalar_like_(a, s)); }

static Series scalar_i64_dispatch_(
    const Series& a, std::int64_t s, const char* who,
    void (*kernel)(const Series&, std::int64_t, const Series&)) {
  PLUSS_CHECK(dtype_of(a.scalar_type()).is_integral(),
              std::string(who) + ": dtype must be integral, got " + std::string(dtype_of(a.scalar_type()).name));
  PLUSS_CHECK(a.platform() == Platform::CPU, std::string(who) + ": currently CPU-only");
  Series out = pluss::codem::factory::empty(a.sizes(), a.scalar_type(), a.platform());
  kernel(a, s, out);
  return out;
}

Series add_i64(const Series& a, std::int64_t s) { return scalar_i64_dispatch_(a, s, "add_i64", &native::cpu::add_i64); }
Series sub_i64(const Series& a, std::int64_t s) { return scalar_i64_dispatch_(a, s, "sub_i64", &native::cpu::sub_i64); }
Series mul_i64(const Series& a, std::int64_t s) { return scalar_i64_dispatch_(a, s, "mul_i64", &native::cpu::mul_i64); }
Series div_i64(const Series& a, std::int64_t s) {
  PLUSS_CHECK(s != 0, "div_i64: division by zero");
  return scalar_i64_dispatch_(a, s, "div_i64", &native::cpu::div_i64);
}
Series mod_i64(const Series& a, std::int64_t s) {
  PLUSS_CHECK(s != 0, "mod_i64: division by zero");
  return scalar_i64_dispatch_(a, s, "mod_i64", &native::cpu::mod_i64);
}
Series pow(const Series& a, double s) {
  if (cpu_fp8(a)) return pow(a.to(ScalarType::Float32), s);
  const bool base_is_int = dtype_of(a.scalar_type()).is_integral();
  const bool exponent_is_integer =
      std::isfinite(s) &&
      (std::trunc(s) == s) &&
      (s >= static_cast<double>(std::numeric_limits<std::int64_t>::min())) &&
      (s <= static_cast<double>(std::numeric_limits<std::int64_t>::max()));
  if (base_is_int && exponent_is_integer && s >= 0.0) {
    return pow(a, pluss::codem::factory::full({}, s, a.scalar_type() == ScalarType::Bool ? ScalarType::Int64 : a.scalar_type()).to(a.platform()));
  }
  // A scalar exponent never widens a floating base (float32.pow(0.5) stays float32), as for mul and div.
  if (!base_is_int) return pow(a, scalar_like_(a, s));
  // Integer base with a fractional exponent: the result is the default float type (float32), as in ATen.
  const ScalarType scalar_dt = ScalarType::Float32;
  return pow(a.to(ScalarType::Float32), pluss::codem::factory::full({}, s, scalar_dt).to(a.platform()));
}

Series& add_(Series& a, double s) { a = add(a, s); return a; }
Series& sub_(Series& a, double s) { a = sub(a, s); return a; }
Series& mul_(Series& a, double s) { a = mul(a, s); return a; }
Series& div_(Series& a, double s) { a = div(a, s); return a; }
Series& add_(Series& a, const Series& b) { a = add(a, b); return a; }
Series& sub_(Series& a, const Series& b) { a = sub(a, b); return a; }
Series& mul_(Series& a, const Series& b) { a = mul(a, b); return a; }
Series& div_(Series& a, const Series& b) { a = div(a, b); return a; }

Series addcmul(const Series& a, const Series& b, const Series& c, double value) {
  return add(a, mul(mul(b, c), value));
}
Series& addcmul_(Series& a, const Series& b, const Series& c, double value) {
  a = addcmul(a, b, c, value);
  return a;
}
Series addcdiv(const Series& a, const Series& b, const Series& c, double value) {
  return add(a, mul(div(b, c), value));
}
Series& addcdiv_(Series& a, const Series& b, const Series& c, double value) {
  a = addcdiv(a, b, c, value);
  return a;
}


static bool on_cuda_complex_(const Series& a) {
  return a.platform() == Platform::CUDA && complex_scalar_type_(a.scalar_type());
}

static Series cuda_complex_part_(native::cuda::ComplexPart part, const Series& a) {
  const ScalarType real_type = a.scalar_type() == ScalarType::Complex64 ? ScalarType::Float32 : ScalarType::Float64;
  const ScalarType type = part == native::cuda::ComplexPart::Conj ? a.scalar_type() : real_type;
  Series out = pluss::codem::factory::empty(a.sizes(), type, Platform::CUDA);
  PLUSS_CHECK(native::cuda::run_complex_part(part, a, out), "complex parts: CUDA kernel failed");
  return out;
}

Series conj(const Series& a) {
  PLUSS_CHECK(a.defined(), "conj: undefined");
  if (on_cuda_complex_(a)) {
    Series out = cuda_complex_part_(native::cuda::ComplexPart::Conj, a);
    maybe_link_unary_op_(out, a, "conj", [](const Series& g) { return conj(g); });
    return out;
  }
  if (a.platform() == Platform::MPS &&
      (a.scalar_type() == ScalarType::Complex64 || a.scalar_type() == ScalarType::Complex128)) {
    if (native::mps::supports_complex_conj(a.scalar_type())) {
      Series out = pluss::codem::factory::empty(a.sizes(), a.scalar_type(), Platform::MPS);
      native::mps::complex_conj(a.contiguous(), out);
      maybe_link_unary_op_(out, a, "conj", [](const Series& g) { return conj(g); });
      return out;
    }
    require_backend_dispatch_supported_(a.platform(), "conj(complex)");
  }
  if (a.scalar_type() == ScalarType::Complex64) {
    Series out = pluss::codem::factory::empty(a.sizes(), ScalarType::Complex64, a.platform());
    auto aa = a.contiguous();
    auto* op = reinterpret_cast<Complex64*>(out.raw_data());
    const auto* ap = reinterpret_cast<const Complex64*>(aa.raw_data());
    for (std::int64_t i=0;i<aa.numel();++i) op[i] = std::conj(ap[i]);
    maybe_link_unary_op_(out, a, "conj", [](const Series& g) { return conj(g); });
    return out;
  }
  if (a.scalar_type() == ScalarType::Complex128) {
    Series out = pluss::codem::factory::empty(a.sizes(), ScalarType::Complex128, a.platform());
    auto aa = a.contiguous();
    auto* op = reinterpret_cast<Complex128*>(out.raw_data());
    const auto* ap = reinterpret_cast<const Complex128*>(aa.raw_data());
    for (std::int64_t i=0;i<aa.numel();++i) op[i] = std::conj(ap[i]);
    maybe_link_unary_op_(out, a, "conj", [](const Series& g) { return conj(g); });
    return out;
  }
  // For real dtypes, conj is identity.
  return a.clone();
}

Series real(const Series& a) {
  PLUSS_CHECK(a.defined(), "real: undefined");
  if (on_cuda_complex_(a)) {
    Series out = cuda_complex_part_(native::cuda::ComplexPart::Real, a);
    maybe_link_unary_op_(out, a, "real", [a](const Series& g) { return complex_real_lift_(g, a.scalar_type()); });
    return out;
  }
  if (a.platform() == Platform::MPS &&
      (a.scalar_type() == ScalarType::Complex64 || a.scalar_type() == ScalarType::Complex128)) {
    if (native::mps::supports_complex_component(a.scalar_type(), ScalarType::Float32)) {
      Series out = pluss::codem::factory::empty(a.sizes(), ScalarType::Float32, Platform::MPS);
      native::mps::complex_component(native::mps::ComplexComponentOp::Real, a.contiguous(), out);
      maybe_link_unary_op_(out, a, "real", [a](const Series& g) { return complex_real_lift_(g, a.scalar_type()); });
      return out;
    }
    require_backend_dispatch_supported_(a.platform(), "real(complex)");
  }
  if (a.scalar_type() == ScalarType::Complex64) {
    Series out = pluss::codem::factory::empty(a.sizes(), ScalarType::Float32, a.platform());
    auto aa = a.contiguous();
    auto* op = reinterpret_cast<float*>(out.raw_data());
    const auto* ap = reinterpret_cast<const Complex64*>(aa.raw_data());
    pluss::msharp::parallel_for(0, aa.numel(), 1 << 15, [&](auto first, auto last) {
      for (auto i = first; i < last; ++i) op[i] = std::real(ap[i]);
    });
    maybe_link_unary_op_(out, a, "real", [a](const Series& g) { return complex_real_lift_(g, a.scalar_type()); });
    return out;
  }
  if (a.scalar_type() == ScalarType::Complex128) {
    Series out = pluss::codem::factory::empty(a.sizes(), ScalarType::Float64, a.platform());
    auto aa = a.contiguous();
    auto* op = reinterpret_cast<double*>(out.raw_data());
    const auto* ap = reinterpret_cast<const Complex128*>(aa.raw_data());
    pluss::msharp::parallel_for(0, aa.numel(), 1 << 15, [&](auto first, auto last) {
      for (auto i = first; i < last; ++i) op[i] = std::real(ap[i]);
    });
    maybe_link_unary_op_(out, a, "real", [a](const Series& g) { return complex_real_lift_(g, a.scalar_type()); });
    return out;
  }
  return a.clone();
}

Series imag(const Series& a) {
  PLUSS_CHECK(a.defined(), "imag: undefined");
  if (on_cuda_complex_(a)) {
    Series out = cuda_complex_part_(native::cuda::ComplexPart::Imag, a);
    maybe_link_unary_op_(out, a, "imag", [a](const Series& g) { return complex_imag_lift_(g, a.scalar_type()); });
    return out;
  }
  if (a.platform() == Platform::MPS &&
      (a.scalar_type() == ScalarType::Complex64 || a.scalar_type() == ScalarType::Complex128)) {
    if (native::mps::supports_complex_component(a.scalar_type(), ScalarType::Float32)) {
      Series out = pluss::codem::factory::empty(a.sizes(), ScalarType::Float32, Platform::MPS);
      native::mps::complex_component(native::mps::ComplexComponentOp::Imag, a.contiguous(), out);
      maybe_link_unary_op_(out, a, "imag", [a](const Series& g) { return complex_imag_lift_(g, a.scalar_type()); });
      return out;
    }
    require_backend_dispatch_supported_(a.platform(), "imag(complex)");
  }
  if (a.scalar_type() == ScalarType::Complex64) {
    Series out = pluss::codem::factory::empty(a.sizes(), ScalarType::Float32, a.platform());
    auto aa = a.contiguous();
    auto* op = reinterpret_cast<float*>(out.raw_data());
    const auto* ap = reinterpret_cast<const Complex64*>(aa.raw_data());
    pluss::msharp::parallel_for(0, aa.numel(), 1 << 15, [&](auto first, auto last) {
      for (auto i = first; i < last; ++i) op[i] = std::imag(ap[i]);
    });
    maybe_link_unary_op_(out, a, "imag", [a](const Series& g) { return complex_imag_lift_(g, a.scalar_type()); });
    return out;
  }
  if (a.scalar_type() == ScalarType::Complex128) {
    Series out = pluss::codem::factory::empty(a.sizes(), ScalarType::Float64, a.platform());
    auto aa = a.contiguous();
    auto* op = reinterpret_cast<double*>(out.raw_data());
    const auto* ap = reinterpret_cast<const Complex128*>(aa.raw_data());
    pluss::msharp::parallel_for(0, aa.numel(), 1 << 15, [&](auto first, auto last) {
      for (auto i = first; i < last; ++i) op[i] = std::imag(ap[i]);
    });
    maybe_link_unary_op_(out, a, "imag", [a](const Series& g) { return complex_imag_lift_(g, a.scalar_type()); });
    return out;
  }
  // A real-valued input already has a real dtype; preserve it while replacing
  // every value with its (zero) imaginary component.
  return pluss::codem::factory::zeros(a.sizes(), a.scalar_type(), a.platform());
}

Series angle(const Series& a) {
  PLUSS_CHECK(a.defined(), "angle: undefined");
  if (on_cuda_complex_(a)) {
    Series out = cuda_complex_part_(native::cuda::ComplexPart::Angle, a);
    maybe_link_unary_op_(out, a, "angle", [a](const Series& g) { return complex_angle_backward_(g, a); });
    return out;
  }
  if (a.platform() == Platform::MPS &&
      (a.scalar_type() == ScalarType::Complex64 || a.scalar_type() == ScalarType::Complex128)) {
    if (native::mps::supports_complex_component(a.scalar_type(), ScalarType::Float32)) {
      Series out = pluss::codem::factory::empty(a.sizes(), ScalarType::Float32, Platform::MPS);
      native::mps::complex_component(native::mps::ComplexComponentOp::Angle, a.contiguous(), out);
      maybe_link_unary_op_(out, a, "angle", [a](const Series& g) { return complex_angle_backward_(g, a); });
      return out;
    }
    require_backend_dispatch_supported_(a.platform(), "angle(complex)");
  }
  if (a.scalar_type() == ScalarType::Complex64) {
    Series out = pluss::codem::factory::empty(a.sizes(), ScalarType::Float32, a.platform());
    auto aa = a.contiguous();
    auto* op = reinterpret_cast<float*>(out.raw_data());
    const auto* ap = reinterpret_cast<const Complex64*>(aa.raw_data());
    for (std::int64_t i=0;i<aa.numel();++i) op[i] = std::arg(ap[i]);
    maybe_link_unary_op_(out, a, "angle", [a](const Series& g) { return complex_angle_backward_(g, a); });
    return out;
  }
  if (a.scalar_type() == ScalarType::Complex128) {
    Series out = pluss::codem::factory::empty(a.sizes(), ScalarType::Float64, a.platform());
    auto aa = a.contiguous();
    auto* op = reinterpret_cast<double*>(out.raw_data());
    const auto* ap = reinterpret_cast<const Complex128*>(aa.raw_data());
    for (std::int64_t i=0;i<aa.numel();++i) op[i] = std::arg(ap[i]);
    maybe_link_unary_op_(out, a, "angle", [a](const Series& g) { return complex_angle_backward_(g, a); });
    return out;
  }
  // For real inputs the angle is atan2(0, x). Delegating to
  // atan2 (rather than a scalar loop) keeps this vectorized and differentiable
  // -- the local slope is 0 everywhere it is defined.
  const ScalarType out_dt =
      (a.scalar_type() == ScalarType::Float64) ? ScalarType::Float64 : ScalarType::Float32;
  auto aa = a.contiguous().to(out_dt);
  const Series zero = scalar_like_(aa, 0.0);
  // pi for negative values, 0 otherwise (-0.0 included), NaN stays NaN.
  const Series pi = scalar_like_(aa, 3.14159265358979323846);
  return where(isnan(aa), aa, where(lt(aa, zero), pi, zero));
}

Series abs(const Series& a) {
  if (cpu_fp8(a)) return abs(a.to(ScalarType::Float32));
  if (cpu_unsigned(a) || (a.platform() == Platform::CPU && a.scalar_type() == ScalarType::Bool)) return a.clone();
  if (on_cuda_complex_(a)) {
    Series out = cuda_complex_part_(native::cuda::ComplexPart::Abs, a);
    maybe_link_unary_op_(out, a, "abs", [a](const Series& g) { return complex_abs_backward_(g, a); });
    return out;
  }
  if (mps_exact_int_(a)) {
    return where(lt(a, scalar_like_(a, 0.0)), neg(a), a);
  }
  if (a.platform() == Platform::MPS &&
      (a.scalar_type() == ScalarType::Complex64 || a.scalar_type() == ScalarType::Complex128)) {
    if (native::mps::supports_complex_component(a.scalar_type(), ScalarType::Float32)) {
      Series out = pluss::codem::factory::empty(a.sizes(), ScalarType::Float32, Platform::MPS);
      native::mps::complex_component(native::mps::ComplexComponentOp::Abs, a.contiguous(), out);
      maybe_link_unary_op_(out, a, "abs", [a](const Series& g) { return complex_abs_backward_(g, a); });
      return out;
    }
    require_backend_dispatch_supported_(a.platform(), "abs(complex)");
  }
  if (a.scalar_type() == ScalarType::Complex64) {
    Series out = pluss::codem::factory::empty(a.sizes(), ScalarType::Float32, a.platform());
    auto aa = a.contiguous();
    auto* op = reinterpret_cast<float*>(out.raw_data());
    const auto* ap = reinterpret_cast<const Complex64*>(aa.raw_data());
    pluss::msharp::parallel_for(0,aa.numel(),8192,[&](auto first,auto last) {
      for (auto i=first;i<last;++i) op[i]=std::abs(ap[i]);
    });
    maybe_link_unary_op_(out, a, "abs", [a](const Series& g) { return complex_abs_backward_(g, a); });
    return out;
  }
  if (a.scalar_type() == ScalarType::Complex128) {
    Series out = pluss::codem::factory::empty(a.sizes(), ScalarType::Float64, a.platform());
    auto aa = a.contiguous();
    auto* op = reinterpret_cast<double*>(out.raw_data());
    const auto* ap = reinterpret_cast<const Complex128*>(aa.raw_data());
    pluss::msharp::parallel_for(0,aa.numel(),8192,[&](auto first,auto last) {
      for (auto i=first;i<last;++i) op[i]=std::abs(ap[i]);
    });
    maybe_link_unary_op_(out, a, "abs", [a](const Series& g) { return complex_abs_backward_(g, a); });
    return out;
  }
  auto out = unary_op_(native::cpu::UnaryOpId::Abs, a);
  if (series_tape::recording_enabled() && series_tape::tracks_slope(a)) {
    auto link = std::make_shared<series_tape::SourceLink>();
    link->op_name = "abs";
    link->parents = {a};
    link->higher_order_support = series_tape::HigherOrderSupport::ConstantJacobian;
    link->propagate = [a](const Series& out_sens) {
      const Series zero = scalar_like_(a, 0.0);
      const Series pos = gt(a, zero).to(a.scalar_type());
      const Series neg = lt(a, zero).to(a.scalar_type());
      const Series slope = sub(pos, neg);
      series_tape::accumulate_sensitivity(a, mul(out_sens, slope));
    };
    series_tape::bind_source_link(out, std::move(link));
  }
  return out;
}
Series& abs_(Series& a) { a = abs(a); return a; }
Series neg(const Series& a) {
  if (cpu_fp8(a)) return neg(a.to(ScalarType::Float32));
  // The GPUs have complex multiplication, not complex negation.
  auto out = (a.platform() != Platform::CPU && complex_scalar_type_(a.scalar_type()))
      ? mul(a, -1.0)
      : mps_exact_int_(a) ? sub(scalar_like_(a, 0.0), a)
      : unary_op_(native::cpu::UnaryOpId::Neg, a);
  if (series_tape::recording_enabled() && series_tape::tracks_slope(a)) {
    auto link = std::make_shared<series_tape::SourceLink>();
    link->op_name = "neg";
    link->parents = {a};
    link->higher_order_support = series_tape::HigherOrderSupport::Traceable;
    link->propagate = [a](const Series& out_sens) {
      series_tape::accumulate_sensitivity(a, out_sens.neg());
    };
    series_tape::bind_source_link(out, std::move(link));
  }
  return out;
}

Series eq(const Series& a, const Series& b) { return cmp_op_(native::cpu::BinaryOpId::Eq, a, b); }
Series ne(const Series& a, const Series& b) { return cmp_op_(native::cpu::BinaryOpId::Ne, a, b); }
Series lt(const Series& a, const Series& b) { return cmp_op_(native::cpu::BinaryOpId::Lt, a, b); }
Series le(const Series& a, const Series& b) { return cmp_op_(native::cpu::BinaryOpId::Le, a, b); }
Series gt(const Series& a, const Series& b) { return cmp_op_(native::cpu::BinaryOpId::Gt, a, b); }
Series ge(const Series& a, const Series& b) { return cmp_op_(native::cpu::BinaryOpId::Ge, a, b); }

Series sqrt(const Series& a) {
  auto needs_float_promotion_for_sqrt = [](ScalarType dt) noexcept {
    if (dt == ScalarType::Bool) return true;
    if (dtype_of(dt).is_integral()) return true;
    switch (dt) {
      case ScalarType::Float8E4M3FN:
      case ScalarType::Float8E5M2:
        return true;
      default:
        return false;
    }
  };

  const bool promote_input = needs_float_promotion_for_sqrt(a.scalar_type());
  const ScalarType in_dt = promote_input ? promote_types(a.scalar_type(), ScalarType::Float32) : a.scalar_type();
  const Series aa = promote_input ? a.to(in_dt) : a;

  Series out = pluss::series::undefined();
  if (aa.platform() == Platform::MPS) {
    const bool supported =
        native::mps::supports_unary_math(native::mps::UnaryMathOp::Sqrt, aa.scalar_type());
    require_mps_support_or_policy_(supported, "sqrt");
    if (supported) {
      out = pluss::codem::factory::empty(aa.sizes(), aa.scalar_type(), aa.platform());
      native::mps::unary_math(native::mps::UnaryMathOp::Sqrt, aa.contiguous(), out);
    } else {
      out = unary_cpu_with_platform_dispatch_policy_(aa, "sqrt", native::cpu::sqrt);
    }
  } else {
    out = unary_cpu_with_platform_dispatch_policy_(aa, "sqrt", native::cpu::sqrt);
  }
  maybe_link_unary_rule_(out, a, "sqrt", autodiff_unary::Rule::Sqrt);
  return out;
}
// Integer and boolean input to a float function runs in float32 on MPS, the CPU's result dtype.
static bool mps_int_input_(const Series& a) {
  return a.platform() == Platform::MPS && (a.scalar_type() == ScalarType::Bool || dtype_of(a.scalar_type()).is_integral());
}

Series exp(const Series& a) {
  if (mps_int_input_(a)) return exp(a.to(ScalarType::Float32));
  Series out = pluss::series::undefined();
  if (a.platform() == Platform::MPS) {
    const bool supported =
        native::mps::supports_unary_math(native::mps::UnaryMathOp::Exp, a.scalar_type());
    require_mps_support_or_policy_(supported, "exp");
    if (supported) {
      out = pluss::codem::factory::empty(a.sizes(), a.scalar_type(), a.platform());
      native::mps::unary_math(native::mps::UnaryMathOp::Exp, a.contiguous(), out);
    } else {
      out = unary_cpu_with_platform_dispatch_policy_(a, "exp", native::cpu::exp);
    }
  } else {
    out = unary_cpu_with_platform_dispatch_policy_(a, "exp", native::cpu::exp);
  }
  maybe_link_unary_rule_(out, a, "exp", autodiff_unary::Rule::Exp);
  return out;
}
Series log(const Series& a) {
  if (mps_int_input_(a)) return log(a.to(ScalarType::Float32));
  Series out = pluss::series::undefined();
  if (a.platform() == Platform::MPS) {
    const bool supported =
        native::mps::supports_unary_math(native::mps::UnaryMathOp::Log, a.scalar_type());
    require_mps_support_or_policy_(supported, "log");
    if (supported) {
      out = pluss::codem::factory::empty(a.sizes(), a.scalar_type(), a.platform());
      native::mps::unary_math(native::mps::UnaryMathOp::Log, a.contiguous(), out);
    } else {
      out = unary_cpu_with_platform_dispatch_policy_(a, "log", native::cpu::log);
    }
  } else {
    out = unary_cpu_with_platform_dispatch_policy_(a, "log", native::cpu::log);
  }
  maybe_link_unary_rule_(out, a, "log", autodiff_unary::Rule::Log);
  return out;
}

Series& exp_(Series& a) {
  a = exp(a);
  return a;
}
Series& log_(Series& a) {
  a = log(a);
  return a;
}
Series& sqrt_(Series& a) {
  a = sqrt(a);
  return a;
}

Series floor(const Series& a) {
  if (a.platform() == Platform::MPS && is_int_value_dtype_(a.scalar_type())) return a.contiguous().clone();
  if (a.platform() == Platform::MPS) {
    Series out = pluss::codem::factory::empty(a.sizes(), a.scalar_type(), a.platform());
    const bool supported =
        native::mps::supports_unary_math(native::mps::UnaryMathOp::Floor, a.scalar_type());
    require_mps_support_or_policy_(supported, "floor");
    if (supported) {
      native::mps::unary_math(native::mps::UnaryMathOp::Floor, a.contiguous(), out);
      return out;
    }
  }
  return unary_cpu_with_platform_dispatch_policy_(a, "floor", native::cpu::floor);
}
Series ceil(const Series& a) {
  if (a.platform() == Platform::MPS && is_int_value_dtype_(a.scalar_type())) return a.contiguous().clone();
  if (a.platform() == Platform::MPS) {
    Series out = pluss::codem::factory::empty(a.sizes(), a.scalar_type(), a.platform());
    const bool supported =
        native::mps::supports_unary_math(native::mps::UnaryMathOp::Ceil, a.scalar_type());
    require_mps_support_or_policy_(supported, "ceil");
    if (supported) {
      native::mps::unary_math(native::mps::UnaryMathOp::Ceil, a.contiguous(), out);
      return out;
    }
  }
  return unary_cpu_with_platform_dispatch_policy_(a, "ceil", native::cpu::ceil);
}
Series round(const Series& a) {
  if (a.platform() == Platform::MPS && is_int_value_dtype_(a.scalar_type())) return a.contiguous().clone();
  if (a.platform() == Platform::MPS) {
    Series out = pluss::codem::factory::empty(a.sizes(), a.scalar_type(), a.platform());
    const bool supported =
        native::mps::supports_unary_math(native::mps::UnaryMathOp::Round, a.scalar_type());
    require_mps_support_or_policy_(supported, "round");
    if (supported) {
      native::mps::unary_math(native::mps::UnaryMathOp::Round, a.contiguous(), out);
      return out;
    }
  }
  return unary_cpu_with_platform_dispatch_policy_(a, "round", native::cpu::round);
}
Series trunc(const Series& a) {
  if (a.platform() == Platform::MPS && is_int_value_dtype_(a.scalar_type())) return a.contiguous().clone();
  if (a.platform() == Platform::MPS) {
    Series out = pluss::codem::factory::empty(a.sizes(), a.scalar_type(), a.platform());
    const bool supported =
        native::mps::supports_unary_math(native::mps::UnaryMathOp::Trunc, a.scalar_type());
    require_mps_support_or_policy_(supported, "trunc");
    if (supported) {
      native::mps::unary_math(native::mps::UnaryMathOp::Trunc, a.contiguous(), out);
      return out;
    }
  }
  return unary_cpu_with_platform_dispatch_policy_(a, "trunc", native::cpu::trunc);
}
Series isnan(const Series& a) {
  auto cpu_route = [](const Series& in, Series& out) { native::cpu::isnan(in, out); };
  if (a.platform() == Platform::MPS && (is_int_value_dtype_(a.scalar_type()) || a.scalar_type() == ScalarType::Bool)) {
    return pluss::codem::factory::zeros(a.sizes(), ScalarType::Bool).to(a.platform());
  }
  if (a.platform() == Platform::MPS && a.scalar_type() == ScalarType::Complex64) {
    return logical_or(isnan(a.real().contiguous()), isnan(a.imag().contiguous()));
  }
  if (a.platform() == Platform::MPS) {
    Series out = pluss::codem::factory::empty(a.sizes(), ScalarType::Bool, a.platform());
    const bool supported =
        native::mps::supports_unary_pred(native::mps::UnaryPredOp::IsNan, a.scalar_type());
    require_mps_support_or_policy_(supported, "isnan");
    if (supported) {
      native::mps::unary_pred(native::mps::UnaryPredOp::IsNan, a.contiguous(), out);
      return out;
    }
  }
  if (a.platform() == Platform::CUDA) {
    Series out = pluss::codem::factory::empty(a.sizes(), ScalarType::Bool, Platform::CUDA);
    if (native::cuda::run_classify(native::cuda::Classify::NaN, a, out)) return out;
  }
  return unary_cpu_with_platform_dispatch_policy_(a, "isnan", cpu_route, ScalarType::Bool);
}
Series isinf(const Series& a) {
  auto cpu_route = [](const Series& in, Series& out) { native::cpu::isinf(in, out); };
  if (a.platform() == Platform::MPS && (is_int_value_dtype_(a.scalar_type()) || a.scalar_type() == ScalarType::Bool)) {
    return pluss::codem::factory::zeros(a.sizes(), ScalarType::Bool).to(a.platform());
  }
  if (a.platform() == Platform::MPS && a.scalar_type() == ScalarType::Complex64) {
    return logical_or(isinf(a.real().contiguous()), isinf(a.imag().contiguous()));
  }
  if (a.platform() == Platform::MPS) {
    Series out = pluss::codem::factory::empty(a.sizes(), ScalarType::Bool, a.platform());
    const bool supported =
        native::mps::supports_unary_pred(native::mps::UnaryPredOp::IsInf, a.scalar_type());
    require_mps_support_or_policy_(supported, "isinf");
    if (supported) {
      native::mps::unary_pred(native::mps::UnaryPredOp::IsInf, a.contiguous(), out);
      return out;
    }
  }
  if (a.platform() == Platform::CUDA) {
    Series out = pluss::codem::factory::empty(a.sizes(), ScalarType::Bool, Platform::CUDA);
    if (native::cuda::run_classify(native::cuda::Classify::Inf, a, out)) return out;
  }
  return unary_cpu_with_platform_dispatch_policy_(a, "isinf", cpu_route, ScalarType::Bool);
}
Series signbit(const Series& a) {
  PLUSS_CHECK(a.platform()!=Platform::CPU || !dtype_of(a.scalar_type()).is_complex(), "signbit: expected real input");
  if (cpu_fp8(a)) return signbit(a.to(ScalarType::Float32));
  const auto& dt = dtype_of(a.scalar_type());
  if (dt.is_floating() && !dt.is_complex()) {
    // True IEEE sign bit: distinguishes -0.0 and -NaN, which `a < 0` misses.
    if (a.platform() == Platform::MPS && a.scalar_type() == ScalarType::Float32) {
      // x < 0, or x == 0 with 1/x = -inf (negative zero); the NaN sign bit is not observable here.
      const Series zero = scalar_like_(a, 0.0);
      return logical_or(lt(a, zero), logical_and(eq(a, zero), lt(reciprocal(a), zero)));
    }
    if (a.platform() == Platform::CUDA) {
      const Series x = a.to(ScalarType::Float64).contiguous();
      Series bit = pluss::codem::factory::empty(a.sizes(), ScalarType::Float64, Platform::CUDA);
      PLUSS_CHECK(native::cuda::run_special(native::cuda::Special::SignBit, x, x, 0.0, bit), "signbit: CUDA kernel refused the operand");
      return gt(bit, scalar_like_(bit, 0.5));
    }
    auto cpu_route = [](const Series& in, Series& out) { native::cpu::signbit(in, out); };
    return unary_cpu_with_platform_dispatch_policy_(a, "signbit", cpu_route, ScalarType::Bool);
  }
  // Integer and boolean values have no signed zero, so `a < 0` is exact.
  return lt(a, scalar_like_(a, 0.0));
}

Series sin(const Series& a) {
  if (mps_int_input_(a)) return sin(a.to(ScalarType::Float32));
  Series out = pluss::series::undefined();
  if (a.platform() == Platform::MPS) {
    const bool supported =
        native::mps::supports_unary_math(native::mps::UnaryMathOp::Sin, a.scalar_type());
    require_mps_support_or_policy_(supported, "sin");
    if (supported) {
      out = pluss::codem::factory::empty(a.sizes(), a.scalar_type(), a.platform());
      native::mps::unary_math(native::mps::UnaryMathOp::Sin, a.contiguous(), out);
    } else {
      out = unary_cpu_with_platform_dispatch_policy_(a, "sin", native::cpu::sin);
    }
  } else {
    out = unary_cpu_with_platform_dispatch_policy_(a, "sin", native::cpu::sin);
  }
  maybe_link_unary_rule_(out, a, "sin", autodiff_unary::Rule::Sin);
  return out;
}
Series cos(const Series& a) {
  if (mps_int_input_(a)) return cos(a.to(ScalarType::Float32));
  Series out = pluss::series::undefined();
  if (a.platform() == Platform::MPS) {
    const bool supported =
        native::mps::supports_unary_math(native::mps::UnaryMathOp::Cos, a.scalar_type());
    require_mps_support_or_policy_(supported, "cos");
    if (supported) {
      out = pluss::codem::factory::empty(a.sizes(), a.scalar_type(), a.platform());
      native::mps::unary_math(native::mps::UnaryMathOp::Cos, a.contiguous(), out);
    } else {
      out = unary_cpu_with_platform_dispatch_policy_(a, "cos", native::cpu::cos);
    }
  } else {
    out = unary_cpu_with_platform_dispatch_policy_(a, "cos", native::cpu::cos);
  }
  maybe_link_unary_rule_(out, a, "cos", autodiff_unary::Rule::Cos);
  return out;
}
Series tanh(const Series& a) {
  if (mps_int_input_(a)) return tanh(a.to(ScalarType::Float32));
  Series out = pluss::series::undefined();
  if (a.platform() == Platform::MPS) {
    const bool supported =
        native::mps::supports_unary_math(native::mps::UnaryMathOp::Tanh, a.scalar_type());
    require_mps_support_or_policy_(supported, "tanh");
    if (supported) {
      out = pluss::codem::factory::empty(a.sizes(), a.scalar_type(), a.platform());
      native::mps::unary_math(native::mps::UnaryMathOp::Tanh, a.contiguous(), out);
    } else {
      out = unary_cpu_with_platform_dispatch_policy_(a, "tanh", native::cpu::tanh);
    }
  } else {
    out = unary_cpu_with_platform_dispatch_policy_(a, "tanh", native::cpu::tanh);
  }
  maybe_link_unary_rule_(out, a, "tanh", autodiff_unary::Rule::Tanh);
  return out;
}

Series tan(const Series& a) {
  if (mps_int_input_(a)) return tan(a.to(ScalarType::Float32));
  if (a.platform() == Platform::MPS) {
    Series out = pluss::codem::factory::empty(a.sizes(), a.scalar_type(), a.platform());
    const bool supported =
        native::mps::supports_unary_math(native::mps::UnaryMathOp::Tan, a.scalar_type());
    require_mps_support_or_policy_(supported, "tan");
    if (supported) {
      native::mps::unary_math(native::mps::UnaryMathOp::Tan, a.contiguous(), out);
      maybe_link_unary_rule_(out, a, "tan", autodiff_unary::Rule::Tan);
      return out;
    }
  }
  Series out = unary_cpu_with_platform_dispatch_policy_(a, "tan", native::cpu::tan);
  maybe_link_unary_rule_(out, a, "tan", autodiff_unary::Rule::Tan);
  return out;
}
Series asin(const Series& a) {
  if (mps_int_input_(a)) return asin(a.to(ScalarType::Float32));
  if (a.platform() == Platform::MPS) {
    Series out = pluss::codem::factory::empty(a.sizes(), a.scalar_type(), a.platform());
    const bool supported =
        native::mps::supports_unary_math(native::mps::UnaryMathOp::Asin, a.scalar_type());
    require_mps_support_or_policy_(supported, "asin");
    if (supported) {
      native::mps::unary_math(native::mps::UnaryMathOp::Asin, a.contiguous(), out);
      maybe_link_unary_rule_(out, a, "asin", autodiff_unary::Rule::Asin);
      return out;
    }
  }
  Series out = unary_cpu_with_platform_dispatch_policy_(a, "asin", native::cpu::asin);
  maybe_link_unary_rule_(out, a, "asin", autodiff_unary::Rule::Asin);
  return out;
}
Series acos(const Series& a) {
  if (mps_int_input_(a)) return acos(a.to(ScalarType::Float32));
  if (a.platform() == Platform::MPS) {
    Series out = pluss::codem::factory::empty(a.sizes(), a.scalar_type(), a.platform());
    const bool supported =
        native::mps::supports_unary_math(native::mps::UnaryMathOp::Acos, a.scalar_type());
    require_mps_support_or_policy_(supported, "acos");
    if (supported) {
      native::mps::unary_math(native::mps::UnaryMathOp::Acos, a.contiguous(), out);
      maybe_link_unary_rule_(out, a, "acos", autodiff_unary::Rule::Acos);
      return out;
    }
  }
  Series out = unary_cpu_with_platform_dispatch_policy_(a, "acos", native::cpu::acos);
  maybe_link_unary_rule_(out, a, "acos", autodiff_unary::Rule::Acos);
  return out;
}
Series atan(const Series& a) {
  if (mps_int_input_(a)) return atan(a.to(ScalarType::Float32));
  if (a.platform() == Platform::MPS) {
    Series out = pluss::codem::factory::empty(a.sizes(), a.scalar_type(), a.platform());
    const bool supported =
        native::mps::supports_unary_math(native::mps::UnaryMathOp::Atan, a.scalar_type());
    require_mps_support_or_policy_(supported, "atan");
    if (supported) {
      native::mps::unary_math(native::mps::UnaryMathOp::Atan, a.contiguous(), out);
      maybe_link_unary_rule_(out, a, "atan", autodiff_unary::Rule::Atan);
      return out;
    }
  }
  Series out = unary_cpu_with_platform_dispatch_policy_(a, "atan", native::cpu::atan);
  maybe_link_unary_rule_(out, a, "atan", autodiff_unary::Rule::Atan);
  return out;
}
Series sinh(const Series& a) {
  if (mps_int_input_(a)) return sinh(a.to(ScalarType::Float32));
  if (a.platform() == Platform::MPS) {
    Series out = pluss::codem::factory::empty(a.sizes(), a.scalar_type(), a.platform());
    const bool supported =
        native::mps::supports_unary_math(native::mps::UnaryMathOp::Sinh, a.scalar_type());
    require_mps_support_or_policy_(supported, "sinh");
    if (supported) {
      native::mps::unary_math(native::mps::UnaryMathOp::Sinh, a.contiguous(), out);
      maybe_link_unary_rule_(out, a, "sinh", autodiff_unary::Rule::Sinh);
      return out;
    }
  }
  Series out = unary_cpu_with_platform_dispatch_policy_(a, "sinh", native::cpu::sinh);
  maybe_link_unary_rule_(out, a, "sinh", autodiff_unary::Rule::Sinh);
  return out;
}
Series cosh(const Series& a) {
  if (mps_int_input_(a)) return cosh(a.to(ScalarType::Float32));
  if (a.platform() == Platform::MPS) {
    Series out = pluss::codem::factory::empty(a.sizes(), a.scalar_type(), a.platform());
    const bool supported =
        native::mps::supports_unary_math(native::mps::UnaryMathOp::Cosh, a.scalar_type());
    require_mps_support_or_policy_(supported, "cosh");
    if (supported) {
      native::mps::unary_math(native::mps::UnaryMathOp::Cosh, a.contiguous(), out);
      maybe_link_unary_rule_(out, a, "cosh", autodiff_unary::Rule::Cosh);
      return out;
    }
  }
  Series out = unary_cpu_with_platform_dispatch_policy_(a, "cosh", native::cpu::cosh);
  maybe_link_unary_rule_(out, a, "cosh", autodiff_unary::Rule::Cosh);
  return out;
}

Series log1p(const Series& a) {
  Series out = unary_op_(native::cpu::UnaryOpId::Log1p, a);
  maybe_link_unary_rule_(out, a, "log1p", autodiff_unary::Rule::Log1p);
  return out;
}
Series expm1(const Series& a) {
  Series out = unary_op_(native::cpu::UnaryOpId::Expm1, a);
  maybe_link_unary_rule_(out, a, "expm1", autodiff_unary::Rule::Expm1);
  return out;
}
Series reciprocal(const Series& a) {
  if (mps_int_input_(a)) return reciprocal(a.to(ScalarType::Float32));
  if (a.platform() == Platform::MPS) {
    Series out = pluss::codem::factory::empty(a.sizes(), a.scalar_type(), a.platform());
    const bool supported =
        native::mps::supports_unary_math(native::mps::UnaryMathOp::Reciprocal, a.scalar_type());
    require_mps_support_or_policy_(supported, "reciprocal");
    if (supported) {
      native::mps::unary_math(native::mps::UnaryMathOp::Reciprocal, a.contiguous(), out);
      maybe_link_unary_rule_(out, a, "reciprocal", autodiff_unary::Rule::Reciprocal);
      return out;
    }
  }
  Series out = unary_cpu_with_platform_dispatch_policy_(a, "reciprocal", native::cpu::reciprocal);
  maybe_link_unary_rule_(out, a, "reciprocal", autodiff_unary::Rule::Reciprocal);
  return out;
}

Series erf(const Series& a) {
  if (a.platform() != Platform::CPU) {
    Series out = stable_erf_noncpu_(a);
    maybe_link_unary_rule_(out, a, "erf", autodiff_unary::Rule::Erf);
    return out;
  }
  Series out = unary_op_(native::cpu::UnaryOpId::Erf, a);
  maybe_link_unary_rule_(out, a, "erf", autodiff_unary::Rule::Erf);
  return out;
}
Series erfc(const Series& a) {
  if (a.platform() != Platform::CPU) {
    Series out = stable_erfc_noncpu_(a);
    maybe_link_unary_rule_(out, a, "erfc", autodiff_unary::Rule::Erfc);
    return out;
  }
  Series out = unary_op_(native::cpu::UnaryOpId::Erfc, a);
  maybe_link_unary_rule_(out, a, "erfc", autodiff_unary::Rule::Erfc);
  return out;
}
// psi(x) = d/dx ln|Gamma(x)|. Backing kernel is float-only; non-CPU inputs are
// bridged through the CPU kernel and moved back. Its reverse delegates to the
// public polygamma operation so the backward pass remains traceable.
Series digamma(const Series& a) {
  Series out = pluss::series::undefined();
  if (a.platform() != Platform::CPU) {
    if (a.platform() == Platform::CUDA) {
      const Series x = a.to(ScalarType::Float64).contiguous();
      Series wide = pluss::codem::factory::empty(x.sizes(), ScalarType::Float64, Platform::CUDA);
      PLUSS_CHECK(native::cuda::run_special(native::cuda::Special::Digamma, x, x, 0.0, wide), "digamma: CUDA kernel refused the operand");
      out = wide.to(dtype_of(a.scalar_type()).is_floating() ? a.scalar_type() : ScalarType::Float64);
    } else {
      const Series x = a.to(ScalarType::Float32).contiguous();
      Series wide = pluss::codem::factory::empty(x.sizes(), ScalarType::Float32, Platform::MPS);
      PLUSS_CHECK(native::mps::run_special(native::mps::Special::Digamma, x, x, 0.0, wide), "digamma: the Metal kernel refused the operand");
      out = wide.to(dtype_of(a.scalar_type()).is_floating() ? a.scalar_type() : ScalarType::Float32);
    }
  } else {
    out = unary_op_(native::cpu::UnaryOpId::Digamma, a);
  }
  maybe_link_unary_op_(out, a, "digamma", [a](const Series& out_sens) {
    return mul(out_sens, a.polygamma(1));
  });
  return out;
}

Series lgamma(const Series& a) {
  Series out = pluss::series::undefined();
  if (a.platform() == Platform::MPS) {
    const auto x = a.contiguous().to(ScalarType::Float32);
    const auto zero = scalar_like_(x, 0.0);
    const auto half = scalar_like_(x, 0.5);
    const auto pi = scalar_like_(x, 3.141592653589793);
    // Reflection maps x < 1/2 onto 1 - x >= 1/2.
    const auto refl = lt(x, half);
    const auto xs = where(refl, sub(scalar_like_(x, 1.0), x), x);
    // Shift by 8 so the Stirling series is accurate: lgamma(xs) = stirling(xs+8) - sum log(xs+k).
    Series shift_log = log(xs);
    for (int k = 1; k < 8; ++k) shift_log = add(shift_log, log(add(xs, scalar_like_(x, static_cast<double>(k)))));
    const auto y = add(xs, scalar_like_(x, 8.0));
    const auto invy = reciprocal(y);
    const auto invy2 = mul(invy, invy);
    const auto corr = add(
        mul(invy, scalar_like_(x, 1.0 / 12.0)),
        add(mul(mul(invy2, invy), scalar_like_(x, -1.0 / 360.0)),
            mul(mul(mul(invy2, invy2), invy), scalar_like_(x, 1.0 / 1260.0))));
    const auto stirling = add(add(sub(mul(sub(y, half), log(y)), y), scalar_like_(x, 0.9189385332046727)), corr);
    auto lg = sub(stirling, shift_log);
    // lgamma(x) = log(pi / |sin(pi x)|) - lgamma(1 - x) for x < 1/2.
    const auto reflected = sub(sub(log(pi), log(abs(sin(mul(pi, x))))), lg);
    lg = where(refl, reflected, lg);
    const auto inf = scalar_like_(x, std::numeric_limits<float>::infinity());
    const auto pole = logical_and(le(x, zero), eq(x, floor(x)));
    lg = where(pole, inf, lg);
    lg = where(isinf(x), inf, lg);
    lg = where(isnan(x), x, lg);
    out = dtype_of(a.scalar_type()).is_floating() ? lg.to(a.scalar_type()) : lg;
  } else {
    out = unary_op_(native::cpu::UnaryOpId::LGamma, a);
  }
  // d/dx lgamma(x) = digamma(x).
  maybe_link_unary_op_(out, a, "lgamma", [a](const Series& out_sens) {
    return mul(out_sens, digamma(a));
  });
  return out;
}

static Series inverse_hyperbolic_input_(const Series& a) {
  const auto dt = a.scalar_type();
  const bool promote = dt == ScalarType::Bool || dtype_of(dt).is_integral() ||
      dt == ScalarType::Float8E4M3FN || dt == ScalarType::Float8E5M2;
  return promote ? a.to(promote_types(dt, ScalarType::Float32)) : a;
}

Series asinh(const Series& a) {
  const Series aa = inverse_hyperbolic_input_(a);
  if (aa.platform() == Platform::MPS) {
    const auto x = aa.contiguous().to(mps_float32_fallback_valid_(aa.scalar_type()) ? ScalarType::Float32 : aa.scalar_type());
    const auto one = scalar_like_(x, 1.0);
    if (x.scalar_type() == ScalarType::Complex64) {  // no ordering to split on: the defining logarithm
      Series out = log(add(x, sqrt(add(mul(x, x), one)))).to(aa.scalar_type());
      maybe_link_unary_rule_(out, a, "asinh", autodiff_unary::Rule::Asinh);
      return out;
    }
    // asinh is odd: work on |x|, so that negative and infinite inputs do not cancel. Past 1e4 the 1 under the root is lost
    // in float32 anyway, and log(2|x|) cannot overflow.
    const auto m = abs(x);
    const auto small = log(add(m, sqrt(add(mul(m, m), one))));
    const auto large = add(log(m), scalar_like_(x, 0.69314718055994530942));
    const auto size = where(gt(m, scalar_like_(x, 1.0e4)), large, small);
    Series out = where(lt(x, scalar_like_(x, 0.0)), neg(size), size).to(aa.scalar_type());
    maybe_link_unary_rule_(out, a, "asinh", autodiff_unary::Rule::Asinh);
    return out;
  }
  Series out = unary_op_(native::cpu::UnaryOpId::Asinh, aa);
  maybe_link_unary_rule_(out, a, "asinh", autodiff_unary::Rule::Asinh);
  return out;
}
Series acosh(const Series& a) {
  const Series aa = inverse_hyperbolic_input_(a);
  if (aa.platform() == Platform::MPS) {
    const auto x = aa.contiguous().to(mps_float32_fallback_valid_(aa.scalar_type()) ? ScalarType::Float32 : aa.scalar_type());
    const auto one = scalar_like_(x, 1.0);
    Series out = log(add(x, mul(sqrt(sub(x, one)), sqrt(add(x, one))))).to(aa.scalar_type());
    maybe_link_unary_rule_(out, a, "acosh", autodiff_unary::Rule::Acosh);
    return out;
  }
  Series out = unary_op_(native::cpu::UnaryOpId::Acosh, aa);
  maybe_link_unary_rule_(out, a, "acosh", autodiff_unary::Rule::Acosh);
  return out;
}
Series atanh(const Series& a) {
  const Series aa = inverse_hyperbolic_input_(a);
  if (aa.platform() == Platform::MPS) {
    const auto x = aa.contiguous().to(mps_float32_fallback_valid_(aa.scalar_type()) ? ScalarType::Float32 : aa.scalar_type());
    const auto one = scalar_like_(x, 1.0);
    Series out = mul(scalar_like_(x, 0.5), log(div(add(one, x), sub(one, x)))).to(aa.scalar_type());
    maybe_link_unary_rule_(out, a, "atanh", autodiff_unary::Rule::Atanh);
    return out;
  }
  Series out = unary_op_(native::cpu::UnaryOpId::Atanh, aa);
  maybe_link_unary_rule_(out, a, "atanh", autodiff_unary::Rule::Atanh);
  return out;
}

// Shape ops
Series squeeze(const Series& a) { return a.squeeze(); }
Series squeeze(const Series& a, std::int64_t dim) { return a.squeeze(dim); }
Series& squeeze_(Series& a) { a = a.squeeze(); return a; }
Series& squeeze_(Series& a, std::int64_t dim) { a = a.squeeze(dim); return a; }

// Bitwise ops. The in-place forms compute through the out-of-place member (which
// carries the integer/bool dtype check) and write back; they must not call the
// `_`-suffixed Series member, which routes back here through the compat invoke
// layer and would recurse without bound.
Series bitwise_not(const Series& a) { return a.bitwise_not(); }
Series& bitwise_not_(Series& a) { a = a.bitwise_not(); return a; }

Series bitwise_and(const Series& a, const Series& b) { return a.bitwise_and(b); }
Series& bitwise_and_(Series& a, const Series& b) { a = a.bitwise_and(b); return a; }

Series bitwise_or(const Series& a, const Series& b) { return a.bitwise_or(b); }
Series& bitwise_or_(Series& a, const Series& b) { a = a.bitwise_or(b); return a; }

Series bitwise_xor(const Series& a, const Series& b) { return a.bitwise_xor(b); }
Series& bitwise_xor_(Series& a, const Series& b) { a = a.bitwise_xor(b); return a; }

Series isfinite(const Series& a) {
  if (cpu_fp8(a)) return isfinite(a.to(ScalarType::Float32));
  auto cpu_route = [](const Series& in, Series& out) { native::cpu::isfinite(in, out); };
  // An integer or boolean is always finite: the answer is "yes" for every element, with no error and no conversion.
  if (is_int_value_dtype_(a.scalar_type()) || a.scalar_type() == ScalarType::Bool) {
    return pluss::codem::factory::ones(a.sizes(), ScalarType::Bool).to(a.platform());
  }
  if (a.dtype().is_complex()) {
    return logical_and(isfinite(a.real().contiguous()), isfinite(a.imag().contiguous()));
  }
  if (a.platform() == Platform::MPS) {
    Series out = pluss::codem::factory::empty(a.sizes(), ScalarType::Bool, a.platform());
    const bool supported =
        native::mps::supports_unary_pred(native::mps::UnaryPredOp::IsFinite, a.scalar_type());
    require_mps_support_or_policy_(supported, "isfinite");
    if (supported) {
      native::mps::unary_pred(native::mps::UnaryPredOp::IsFinite, a.contiguous(), out);
      return out;
    }
  }
  if (a.platform() == Platform::CUDA) {
    Series out = pluss::codem::factory::empty(a.sizes(), ScalarType::Bool, Platform::CUDA);
    if (native::cuda::run_classify(native::cuda::Classify::Finite, a, out)) return out;
  }
  return unary_cpu_with_platform_dispatch_policy_(a, "isfinite", cpu_route, ScalarType::Bool);
}

Series invalid(const Series& a) {
  PLUSS_CHECK(a.defined(), "invalid: undefined");

  switch (a.scalar_type()) {
    case ScalarType::Float16:
    case ScalarType::BFloat16:
    case ScalarType::Float32:
    case ScalarType::Float64:
      return logical_not(isfinite(a));
    case ScalarType::Complex64:
    case ScalarType::Complex128: {
      if (a.platform() != Platform::CPU) {
        return logical_or(invalid(real(a)), invalid(imag(a)));
      }

      const Series aa = a.contiguous();
      Series out = pluss::codem::factory::empty(aa.sizes(), ScalarType::Bool, Platform::CPU);
      auto* op = reinterpret_cast<std::uint8_t*>(out.raw_data());

      if (aa.scalar_type() == ScalarType::Complex64) {
        const auto* ap = reinterpret_cast<const Complex64*>(aa.raw_data());
        for (std::int64_t i = 0; i < aa.numel(); ++i) {
          op[i] = (!std::isfinite(std::real(ap[i])) || !std::isfinite(std::imag(ap[i]))) ? 1 : 0;
        }
      } else {
        const auto* ap = reinterpret_cast<const Complex128*>(aa.raw_data());
        for (std::int64_t i = 0; i < aa.numel(); ++i) {
          op[i] = (!std::isfinite(std::real(ap[i])) || !std::isfinite(std::imag(ap[i]))) ? 1 : 0;
        }
      }
      return out;
    }
    default:
      return pluss::codem::factory::zeros(a.sizes(), ScalarType::Bool, a.platform());
  }
}

Series invalid_index(const Series& a) {
  PLUSS_CHECK(a.defined(), "invalid_index: undefined");
  if (a.numel() == 0) {
    return pluss::codem::factory::empty({0}, ScalarType::Int64, a.platform());
  }

  const Series mask = invalid(a);
  if (a.platform() != Platform::CPU) return nonzero(mask.contiguous().reshape({mask.numel()})).flatten(0, -1);
  const Series flat_mask = mask.contiguous().reshape({mask.numel()});
  const auto* mp = reinterpret_cast<const std::uint8_t*>(flat_mask.raw_data());

  std::int64_t count = 0;
  for (std::int64_t i = 0; i < flat_mask.numel(); ++i) {
    if (mp[i]) ++count;
  }

  Series out = pluss::codem::factory::empty({count}, ScalarType::Int64, mask.platform());
  auto* op = reinterpret_cast<std::int64_t*>(out.raw_data());
  for (std::int64_t i = 0, j = 0; i < flat_mask.numel(); ++i) {
    if (mp[i]) op[j++] = i;
  }
  return out;
}

Series logical_not(const Series& a) {
  PLUSS_CHECK(a.scalar_type() == ScalarType::Bool, "logical_not: expects bool tensor");
  const Series af = a.to(ScalarType::Float32);
  return eq(af, scalar_like_(af, 0.0));
}

Series logical_and(const Series& a, const Series& b) {
  PLUSS_CHECK(a.defined() && b.defined(), "logical_and: undefined");
  require_same_platform(a, b, "logical_and");
  PLUSS_CHECK(a.scalar_type() == ScalarType::Bool && b.scalar_type() == ScalarType::Bool, "logical_and: expects bool tensors");
  const auto shape = SeriesIterator::broadcast_shape(a.sizes(), b.sizes());
  const Series af = a.expand(shape, true).to(ScalarType::Float32);
  const Series bf = b.expand(shape, true).to(ScalarType::Float32);
  return gt(mul(af, bf), scalar_like_(af, 0.5));
}

Series logical_or(const Series& a, const Series& b) {
  PLUSS_CHECK(a.defined() && b.defined(), "logical_or: undefined");
  require_same_platform(a, b, "logical_or");
  PLUSS_CHECK(a.scalar_type() == ScalarType::Bool && b.scalar_type() == ScalarType::Bool, "logical_or: expects bool tensors");
  const auto shape = SeriesIterator::broadcast_shape(a.sizes(), b.sizes());
  const Series af = a.expand(shape, true).to(ScalarType::Float32);
  const Series bf = b.expand(shape, true).to(ScalarType::Float32);
  return gt(add(af, bf), scalar_like_(af, 0.0));
}

Series logical_xor(const Series& a, const Series& b) {
  PLUSS_CHECK(a.defined() && b.defined(), "logical_xor: undefined");
  require_same_platform(a, b, "logical_xor");
  PLUSS_CHECK(a.scalar_type() == ScalarType::Bool && b.scalar_type() == ScalarType::Bool, "logical_xor: expects bool tensors");
  const auto shape = SeriesIterator::broadcast_shape(a.sizes(), b.sizes());
  const Series af = a.expand(shape, true).to(ScalarType::Float32);
  const Series bf = b.expand(shape, true).to(ScalarType::Float32);
  return gt(abs(sub(af, bf)), scalar_like_(af, 0.5));
}

Series masked_select(const Series& a, const Series& mask) {
  PLUSS_CHECK(mask.scalar_type() == ScalarType::Bool, "masked_select: mask must be bool");
  require_same_platform(a, mask, "masked_select");
  auto bind_backward = [&](Series out) {
    if (!series_tape::recording_enabled() || !series_tape::tracks_slope(a) ||
        !dtype_of(a.scalar_type()).is_floating()) {
      return out;
    }
    auto link = std::make_shared<series_tape::SourceLink>();
    link->op_name = "masked_select";
    link->parents = {a};
    link->higher_order_support = series_tape::HigherOrderSupport::ConstantJacobian;
    link->propagate = [a, mask](const Series& out_sens) {
      series_tape::DisableGrad no_grad;
      Series grad = pluss::codem::factory::zeros(a.sizes(), a.scalar_type()).to(a.platform());
      Series source = out_sens;
      if (source.platform() != a.platform()) source = source.to(a.platform());
      if (source.scalar_type() != a.scalar_type()) source = source.to(a.scalar_type());
      masked_scatter_(grad, mask, source.flatten(0, -1));
      series_tape::accumulate_sensitivity(a, grad);
    };
    series_tape::clear_source_link(out);
    series_tape::bind_source_link(out, std::move(link));
    return out;
  };
  if (a.platform() == Platform::MPS) {
    const auto bshape = SeriesIterator::broadcast_shape(a.sizes(), mask.sizes());
    {
      auto asz = a.sizes();
      PLUSS_CHECK(asz.size() == bshape.size(), "masked_select: a must match broadcasted shape");
      PLUSS_CHECK(std::equal(asz.begin(), asz.end(), bshape.begin()), "masked_select: a must match broadcasted shape");
    }
    const std::array<std::int64_t, 1> flat_shape{{a.numel()}};
    const Series aa_flat = a.contiguous().reshape(std::span<const std::int64_t>(flat_shape.data(), flat_shape.size()));
    const Series mm_flat = mask.expand(std::span<const std::int64_t>(bshape.data(), bshape.size()), /*implicit=*/true)
                               .contiguous()
                               .reshape(std::span<const std::int64_t>(flat_shape.data(), flat_shape.size()));
    const Series nz2d = nonzero(mm_flat);
    if (nz2d.numel() == 0) {
      return bind_backward(pluss::codem::factory::empty({0}, a.scalar_type(), a.platform()));
    }
    const Series idx = nz2d.squeeze(-1).contiguous().clone();
    return bind_backward(gather(aa_flat, 0, idx));
  }
  auto cpu_route = [&]() -> Series {
    // Broadcast mask to a's shape (Torch-like).
    auto bshape = SeriesIterator::broadcast_shape(a.sizes(), mask.sizes());
    {
      auto asz = a.sizes();
      PLUSS_CHECK(asz.size() == bshape.size(), "masked_select: a must match broadcasted shape");
      PLUSS_CHECK(std::equal(asz.begin(), asz.end(), bshape.begin()), "masked_select: a must match broadcasted shape");
    }
    return native::cpu::masked_select(a,mask);
  };

  if (a.platform() == Platform::CUDA) {
    const bool native_enabled = native::cuda::native_masking_enabled();
    const bool native_strict = native::cuda::native_masking_strict();
    const bool route_supported = native::cuda::supports_masked_select(a, mask);
    return bind_backward(cuda_device_or_bridge_(
        "masked_select",
        [&]() -> Series {
          return native::cuda::run_masked_select(a, mask);
        },
        cpu_route));
  }

  require_backend_dispatch_supported_(a.platform(), "masked_select");
  return bind_backward(cpu_route());
}


Series masked_fill(const Series& a, const Series& mask, const Series& value) {
  PLUSS_CHECK(mask.scalar_type() == ScalarType::Bool, "masked_fill: mask must be bool");
  PLUSS_CHECK(value.dim() == 0, "masked_fill: value must be a rank-zero scalar Series");
  require_same_platform(a, mask, "masked_fill");
  require_same_platform(a, value, "masked_fill");
  return where(mask, value.to(a.scalar_type()), a);
}

Series masked_fill(const Series& a, const Series& mask, double value) {
  Series scalar = pluss::codem::factory::full({}, value, a.scalar_type()).to(a.platform());
  return masked_fill(a, mask, scalar);
}

Series& masked_fill_(Series& a, const Series& mask, const Series& value) {
  PLUSS_CHECK(mask.scalar_type() == ScalarType::Bool, "masked_fill_: mask must be bool");
  PLUSS_CHECK(value.dim() == 0, "masked_fill_: value must be a rank-zero scalar Series");
  require_same_platform(a, mask, "masked_fill_");
  require_same_platform(a, value, "masked_fill_");
  auto shape = SeriesIterator::broadcast_shape(a.sizes(), mask.sizes());
  // If shapes differ, expand a to shape then write back only if same storage: for now require same shape to keep safe alias invariants.
  {
    auto asz = a.sizes();
    PLUSS_CHECK(asz.size() == shape.size(), "masked_fill_: shape mismatch (in-place requires mask broadcast to match a)");
    PLUSS_CHECK(std::equal(asz.begin(), asz.end(), shape.begin()), "masked_fill_: shape mismatch (in-place requires mask broadcast to match a)");
  }
  if (a.platform() == Platform::MPS) {
    const std::array<std::int64_t, 1> flat_shape{{a.numel()}};
    const Series mm_flat =
        mask.expand(shape, true)
            .contiguous()
            .reshape(std::span<const std::int64_t>(flat_shape.data(), flat_shape.size()));
    const Series nz2d = nonzero(mm_flat);
    const std::int64_t count = nz2d.numel();
    if (count == 0) {
      return a;
    }
    const Series idx = nz2d.squeeze(-1).contiguous().clone();
    const std::array<std::int64_t, 1> src_shape{{count}};
    const std::array<std::int64_t, 1> one_shape{{1}};
    const Series scalar_v =
        value.to(a.scalar_type())
            .contiguous()
            .reshape(std::span<const std::int64_t>(one_shape.data(), one_shape.size()));
    const Series ss = scalar_v
                          .expand(std::span<const std::int64_t>(src_shape.data(), src_shape.size()), true)
                          .contiguous();
    Series out = a.contiguous();
    Series out_flat = out.reshape(std::span<const std::int64_t>(flat_shape.data(), flat_shape.size()));
    out_flat = scatter(out_flat, 0, idx, ss);
    { const ::pluss::detail::ResultRead sync_; (void)static_cast<const Series&>(out_flat).raw_data(); }
    out = out_flat.reshape(shape);
    a.copy_(out);
    return a;
  }
  auto cpu_apply = [&](Series& target) -> Series& {
    const Series mm = mask.expand(shape, true);
    Series vv = value.to(target.scalar_type()).contiguous();
    const auto item = target.dtype().itemsize;
    const std::byte* vp = vv.raw_data();
    auto* ap = reinterpret_cast<std::byte*>(target.raw_mutable_data());

    if (target.is_contiguous() && mm.is_contiguous()) {
      const auto* mp = reinterpret_cast<const std::uint8_t*>(mm.raw_data());
      const auto n = target.numel();
      for (std::int64_t i = 0; i < n; ++i) {
        if (!mp[i]) continue;
        std::memcpy(ap + i * item, vp, (std::size_t)item);
      }
      return target;
    }

    const auto* mp = reinterpret_cast<const std::uint8_t*>(mm.raw_data());
    SeriesIterator it = SeriesIterator::unary(mm, target);
    it.for_each_index([&](std::int64_t, std::int64_t m_off, std::int64_t, std::int64_t out_off) {
      if (!mp[m_off]) return;
      std::memcpy(
          ap + static_cast<std::ptrdiff_t>(out_off) * static_cast<std::ptrdiff_t>(item),
          vp,
          static_cast<std::size_t>(item));
    });
    return target;
  };

  if (a.platform() == Platform::CUDA) {
    a.copy_(where(mask, value.to(a.scalar_type()), a.detach()).detach());
    return a;
  }

  require_backend_dispatch_supported_(a.platform(), "masked_fill_");
  cpu_apply(a);
  return a;
}

Series& masked_fill_(Series& a, const Series& mask, double value) {
  auto v = pluss::codem::factory::full({}, value, a.scalar_type()).to(a.platform());
  return masked_fill_(a, mask, v);
}

static std::vector<std::int64_t> out_sizes_for_reduce_(std::span<const std::int64_t> sizes, std::int64_t dim, bool keepdim) {
  std::vector<std::int64_t> out(sizes.begin(), sizes.end());
  if (dim < 0) dim += (std::int64_t)out.size();
  PLUSS_CHECK(dim >= 0 && dim < (std::int64_t)out.size(), "reduce: dim out of range");
  if (keepdim) out[(std::size_t)dim] = 1;
  else out.erase(out.begin() + dim);
  return out;
}

static Series maybe_keepdim_(Series out, std::span<const std::int64_t> in_sizes, std::int64_t dim, bool keepdim) {
  if (!keepdim) return out;
  const auto nd = static_cast<std::int64_t>(in_sizes.size());
  if (nd == 0) return out;
  if (dim < 0) dim += nd;
  PLUSS_CHECK(dim >= 0 && dim < nd, "reduce: dim out of range");
  std::vector<std::int64_t> ks(in_sizes.begin(), in_sizes.end());
  ks[(std::size_t)dim] = 1;
  return out.reshape(ks);
}

static Series reverse_dim_(const Series& x, std::int64_t dim) {
  const auto nd = x.dim();
  if (dim < 0) dim += nd;
  PLUSS_CHECK(dim >= 0 && dim < nd, "reverse_dim: dim out of range");
  const std::int64_t n = x.sizes()[static_cast<std::size_t>(dim)];
  Series idx = pluss::codem::factory::arange(static_cast<double>(n - 1), -1.0, -1.0, ScalarType::Int64).to(x.platform());
  std::vector<std::int64_t> idx_shape(static_cast<std::size_t>(nd), 1);
  idx_shape[static_cast<std::size_t>(dim)] = n;
  const Series expanded = idx.reshape(idx_shape).expand(x.sizes(), true).contiguous();
  return gather(x, dim, expanded);
}

// Reverse-mode rule for prod(input, dim, keepdim). Mirrors the exclusive-scan
// formulation used as the reference "safe zeros" path: the gradient w.r.t. each
// element is grad times the product of every *other* element along `dim`, which
// is computed exactly (including lanes with one or many zeros) as the product
// of an exclusive prefix scan and an exclusive suffix scan. Fully vectorized:
// two cumprods plus two axis reversals.
static Series prod_dim_backward_(const Series& grad_out, const Series& input,
                                 std::int64_t dim, bool keepdim) {
  const auto nd = static_cast<std::int64_t>(input.dim());
  if (nd == 0) return grad_out;
  if (dim < 0) dim += nd;

  std::vector<std::int64_t> keep_sizes(input.sizes().begin(), input.sizes().end());
  keep_sizes[static_cast<std::size_t>(dim)] = 1;
  const Series grad = keepdim ? grad_out : grad_out.reshape(keep_sizes);

  const std::int64_t n = input.sizes()[static_cast<std::size_t>(dim)];
  if (n <= 1) return grad;  // grad is already input-shaped for a size<=1 axis

  const Series ones = pluss::codem::factory::ones(keep_sizes, input.scalar_type()).to(input.platform());

  const Series prefix_in = ones.unite({input.narrow_copy(dim, 0, n - 1)}, dim);
  const Series excl_prefix = prefix_in.cumprod(dim);

  const Series suffix_rev = reverse_dim_(input.narrow_copy(dim, 1, n - 1), dim);
  const Series suffix_in = ones.unite({suffix_rev}, dim);
  const Series excl_suffix = reverse_dim_(suffix_in.cumprod(dim), dim);

  Series excl = excl_prefix.mul(excl_suffix);
  if (dtype_of(input.scalar_type()).is_complex()) excl = conjugate_if_complex_(excl);
  return grad.mul(excl);
}

static void maybe_link_extrema_reduce_(
    const Series& out,
    const Series& input,
    const Series& reduced,
    std::int64_t dim,
    bool keepdim,
    const char* op_name) {
  if (!series_tape::recording_enabled() || !series_tape::tracks_slope(input)) return;
  auto link = std::make_shared<series_tape::SourceLink>();
  link->op_name = op_name;
  link->parents = {input};
  link->propagate = [input, saved = series_tape::SavedOutput(reduced), dim, keepdim](const Series& out_sens) {
    const Series reduced = saved;
    Series value = reduced;
    Series sens = out_sens;
    if (!keepdim) {
      value = value.unsqueeze(dim);
      sens = sens.unsqueeze(dim);
    }
    value = value.expand(input.sizes(), true);
    sens = sens.expand(input.sizes(), true);
    if (sens.scalar_type() != input.scalar_type()) sens = sens.to(input.scalar_type());
    if (sens.platform() != input.platform()) sens = sens.to(input.platform());

    const Series mask = eq(input, value);
    const Series mask_value = mask.to(input.scalar_type());
    const Series count = sum(mask_value, dim, /*keepdim=*/true).expand(input.sizes(), true);
    const Series grad = mask_value.mul(sens).div(count);
    series_tape::accumulate_sensitivity(input, grad);
  };
  series_tape::bind_source_link(out, std::move(link));
}

static void maybe_link_extrema_all_reduce_(
    const Series& out,
    const Series& input,
    const Series& reduced,
    const char* op_name) {
  if (!series_tape::recording_enabled() || !series_tape::tracks_slope(input)) return;
  auto link = std::make_shared<series_tape::SourceLink>();
  link->op_name = op_name;
  link->parents = {input};
  link->propagate = [input, saved = series_tape::SavedOutput(reduced)](const Series& out_sens) {
    const Series reduced = saved;
    Series value = reduced.expand(input.sizes(), true);
    Series sens = out_sens.expand(input.sizes(), true);
    if (sens.scalar_type() != input.scalar_type()) sens = sens.to(input.scalar_type());
    if (sens.platform() != input.platform()) sens = sens.to(input.platform());

    const Series mask = eq(input, value);
    const Series mask_value = mask.to(input.scalar_type());
    const Series count = sum(mask_value).expand(input.sizes(), true);
    const Series grad = mask_value.mul(sens).div(count);
    series_tape::accumulate_sensitivity(input, grad);
  };
  series_tape::bind_source_link(out, std::move(link));
}

// Exact integer paths on MPS. The float32 fallback loses integers above 2^24 (int32 too, not only int64), so these use
// the native int32/int64 kernels (add, sub, mul, compare, where, truncating divide) and compose the rest from them.
// Reduce `dim` by halving: combine(x[:h], x[h:2h]) with an odd leftover carried along, log2(n) exact steps.
template <class Combine>
static Series mps_int_reduce_dim_(const Series& a, std::int64_t dim, bool keepdim, Combine combine) {
  Series x = a.contiguous();
  const auto nd = x.dim();
  if (dim < 0) dim += nd;
  if (dim != 0) x = x.transpose(0, dim).contiguous();
  auto n = x.sizes()[0];
  while (n > 1) {
    const auto h = n / 2;
    Series merged = combine(x.slice(0, 0, h).contiguous(), x.slice(0, h, 2 * h).contiguous());
    x = (n % 2 == 1) ? merged.unite({x.slice(0, 2 * h, n).contiguous()}, 0) : merged;
    n = x.sizes()[0];
  }
  if (dim != 0) x = x.transpose(0, dim).contiguous();
  return keepdim ? x : x.squeeze(dim);
}

bool has_zero_integer_divisor(const Series& a, const Series& b) {
  if (!is_int_value_dtype_(a.scalar_type()) || !is_int_value_dtype_(b.scalar_type()) || b.numel() == 0) {
    return false;
  }
  return eq(b, scalar_like_(b, 0.0)).any().item<bool>();
}

Series mps_int_truncating_divide(const Series& a, const Series& b) {
  const ScalarType dt = promote_types(a.scalar_type(), b.scalar_type());
  const Series aa = a.to(dt).contiguous();
  const Series bb = b.to(dt).contiguous();
  Series out = pluss::codem::factory::empty(SeriesIterator::broadcast_shape(aa.sizes(), bb.sizes()), dt, Platform::MPS);
  native::mps::binary(native::cpu::BinaryOpId::Div, aa, bb, out);
  return out;
}

bool mps_exact_int_pair(const Series& a, const Series& b) {
  return mps_exact_int_(a) && mps_exact_int_(b);
}

Series mps_int_floor_divide(const Series& a, const Series& b) {
  const Series q = mps_int_truncating_divide(a, b);
  const Series r = sub(a.to(q.scalar_type()), mul(q, b.to(q.scalar_type())));
  const Series zero = scalar_like_(r, 0.0);
  const Series differs = ne(lt(r, zero), lt(b.to(q.scalar_type()), zero));
  return where(logical_and(ne(r, zero), differs), sub(q, scalar_like_(q, 1.0)), q);
}

Series sum(const Series& a) {
  PLUSS_CHECK(a.defined(), "sum: undefined");
  if (a.platform()==Platform::CPU && (dtype_of(a.scalar_type()).is_integral() ||
      a.scalar_type()==ScalarType::Bool || a.scalar_type()==ScalarType::Float8E4M3FN ||
      a.scalar_type()==ScalarType::Float8E5M2)) {
    const auto dt=a.scalar_type();
    const bool fp8=dt==ScalarType::Float8E4M3FN || dt==ScalarType::Float8E5M2;
    const auto target=fp8 ? ScalarType::Float32 : dt==ScalarType::UInt64 ? dt : ScalarType::Int64;
    if (fp8 && series_tape::recording_enabled() && series_tape::tracks_slope(a))
      return sum(a.to(target));
    auto out=factory::empty({},target,a.platform());
    native::cpu::sum_all(a.contiguous(),out);
    return out;
  }
  if ((a.scalar_type() == ScalarType::Bool || (dtype_of(a.scalar_type()).is_integral() &&
      a.scalar_type() != ScalarType::Int64 && a.scalar_type() != ScalarType::UInt64)))
    return sum(a.to(ScalarType::Int64));  // integer sums and products return int64, as in ATen
  if (a.dim() == 0) {
    Series out = a.clone();
    maybe_link_unary_op_(out, a, [](const Series& g) { return g; });
    return out;
  }
  auto aa = a.contiguous();
  if (aa.scalar_type() == ScalarType::Bool) {
    // Bool sum is a count reduction.
    aa = aa.to(ScalarType::Int64);
  }
  if (aa.platform() != Platform::CPU) {
    if (aa.platform() == Platform::MPS) {
      Series cur = aa;
      for (std::int64_t d = static_cast<std::int64_t>(cur.dim()) - 1; d >= 0; --d) {
        cur = sum(cur, d, false);
      }
      if (series_tape::recording_enabled() && series_tape::tracks_slope(a)) {
        auto link = std::make_shared<series_tape::SourceLink>();
        link->op_name = "sum";
        link->parents = {a};
        link->higher_order_support = series_tape::HigherOrderSupport::Traceable;
        link->propagate = [a](const Series& out_sens) {
          const Series ga = pluss::codem::factory::ones(a.sizes(), a.scalar_type()).to(a.platform()).mul(out_sens);
          series_tape::accumulate_sensitivity(a, ga);
        };
        series_tape::bind_source_link(cur, std::move(link));
      }
      return cur;
    }
    if (aa.platform() == Platform::CUDA) {
      const bool native_enabled = native::cuda::native_reduction_enabled();
      const bool native_strict = native::cuda::native_reduction_strict();
      const bool route_supported = native::cuda::supports_sum_reduction(aa);
      if (native_enabled && route_supported) {
        Series out = pluss::codem::factory::empty({}, aa.scalar_type(), aa.platform());
        if (!native::cuda::run_sum_reduction(aa, out)) {
          PLUSS_FAIL("sum: native CUDA reduction kernel launch failed");
        }
        if (series_tape::recording_enabled() && series_tape::tracks_slope(a)) {
          auto link = std::make_shared<series_tape::SourceLink>();
          link->op_name = "sum";
          link->parents = {a};
          link->higher_order_support = series_tape::HigherOrderSupport::Traceable;
          link->propagate = [a](const Series& out_sens) {
            const Series ga = pluss::codem::factory::ones(a.sizes(), a.scalar_type()).to(a.platform()).mul(out_sens);
            series_tape::accumulate_sensitivity(a, ga);
          };
          series_tape::bind_source_link(out, std::move(link));
        }
        return out;
      }
      (void)cuda_route_or_bridge_(
          "sum",
          native_enabled,
          native_strict,
          route_supported,
          [&]() { return aa; });
    } else {
      require_backend_dispatch_supported_(aa.platform(), "sum");
    }
  }
  Series out = pluss::codem::factory::empty({}, aa.scalar_type(), aa.platform());
  native::cpu::sum_all(aa, out);
  if (series_tape::recording_enabled() && series_tape::tracks_slope(a)) {
    auto link = std::make_shared<series_tape::SourceLink>();
    link->op_name = "sum";
    link->parents = {a};
    link->higher_order_support = series_tape::HigherOrderSupport::Traceable;
    link->propagate = [a](const Series& out_sens) {
      const Series ga = pluss::codem::factory::ones(a.sizes(), a.scalar_type()).to(a.platform()).mul(out_sens);
      series_tape::accumulate_sensitivity(a, ga);
    };
    series_tape::bind_source_link(out, std::move(link));
  }
  return out;
}

// A dense matrix transpose can be reduced along the opposite physical axis.
// The logical output shape and the differentiation axis remain unchanged.
static bool dense_transpose_cpu(const Series& a) {
  return a.platform()==Platform::CPU && a.dim()==2 && !a.is_contiguous() &&
         (a.scalar_type()==ScalarType::Float32 || a.scalar_type()==ScalarType::Float64) &&
         a.stride(0)==1 && a.stride(1)==a.size(0);
}

Series sum(const Series& a, std::int64_t dim, bool keepdim) {
  PLUSS_CHECK(a.defined(), "sum: undefined");
  if (a.dim() == 0) {
    const bool widen_int = (a.scalar_type() == ScalarType::Bool ||
                           (dtype_of(a.scalar_type()).is_integral() && a.scalar_type() != ScalarType::Int64 && a.scalar_type() != ScalarType::UInt64));
    Series out = widen_int ? a.to(ScalarType::Int64) : a.clone();
    maybe_link_unary_op_(out, a, [](const Series& g) { return g; });
    return out;
  }
  auto aa = dense_transpose_cpu(a) ? a : a.contiguous();
  if (aa.scalar_type() == ScalarType::Bool) {
    // Bool sum is a count reduction.
    aa = aa.to(ScalarType::Int64);
  } else if (dtype_of(aa.scalar_type()).is_integral() && aa.scalar_type() != ScalarType::Int64 &&
             aa.scalar_type() != ScalarType::UInt64) {
    aa = aa.to(ScalarType::Int64);  // integer sums accumulate and return int64, as in ATen
  }
  if (mps_exact_int_(aa) && aa.numel() > 0 && !series_tape::tracks_slope(aa)) {
    return mps_int_reduce_dim_(aa, dim, keepdim, [](const Series& l, const Series& r) { return add(l, r); });
  }
  const auto nd = aa.dim();
  if (dim < 0) dim += nd;
  auto out_sizes = out_sizes_for_reduce_(aa.sizes(), dim, /*keepdim=*/false);
  Series out = pluss::codem::factory::empty(out_sizes, aa.scalar_type(), aa.platform());
  if (aa.platform() != Platform::CPU) {
    if (aa.platform() == Platform::MPS) {
      if (native::mps::supports_sum_dim(aa.scalar_type())) {
        native::mps::sum_dim(aa, dim, out);
        auto reduced = maybe_keepdim_(out, aa.sizes(), dim, keepdim);
        if (series_tape::recording_enabled() && series_tape::tracks_slope(a)) {
          const auto norm_dim = dim;
          auto link = std::make_shared<series_tape::SourceLink>();
          link->op_name = "sum(dim)";
          link->parents = {a};
          link->higher_order_support = series_tape::HigherOrderSupport::Traceable;
          link->propagate = [a, norm_dim, keepdim](const Series& out_sens) {
            Series shaped = out_sens;
            if (!keepdim) {
              shaped = shaped.unsqueeze(norm_dim);
            }
            shaped = shaped.expand(a.sizes(), true);
            const Series ga = pluss::codem::factory::ones(a.sizes(), a.scalar_type()).to(a.platform()).mul(shaped);
            series_tape::accumulate_sensitivity(a, ga);
          };
          series_tape::bind_source_link(reduced, std::move(link));
        }
        return reduced;
      }
      const bool supports_f32 = mps_float32_fallback_valid_(aa.scalar_type()) && native::mps::supports_sum_dim(ScalarType::Float32);
      require_mps_support_or_policy_(supports_f32, "sum(dim)");
      if (supports_f32) {
        const Series aa_f = aa.to(ScalarType::Float32).contiguous();
        Series out_f = pluss::codem::factory::empty(out_sizes, ScalarType::Float32, aa.platform());
        native::mps::sum_dim(aa_f, dim, out_f);
        out = out_f.to(aa.scalar_type());
      } else {
        native::cpu::sum_dim(aa, dim, out);
      }
      auto reduced = maybe_keepdim_(out, aa.sizes(), dim, keepdim);
      if (series_tape::recording_enabled() && series_tape::tracks_slope(a)) {
        const auto norm_dim = dim;
        auto link = std::make_shared<series_tape::SourceLink>();
        link->op_name = "sum(dim)";
        link->parents = {a};
        link->higher_order_support = series_tape::HigherOrderSupport::Traceable;
        link->propagate = [a, norm_dim, keepdim](const Series& out_sens) {
          Series shaped = out_sens;
          if (!keepdim) {
            shaped = shaped.unsqueeze(norm_dim);
          }
          shaped = shaped.expand(a.sizes(), true);
          const Series ga = pluss::codem::factory::ones(a.sizes(), a.scalar_type()).to(a.platform()).mul(shaped);
          series_tape::accumulate_sensitivity(a, ga);
        };
        series_tape::bind_source_link(reduced, std::move(link));
      }
      return reduced;
    }
    if (aa.platform() == Platform::CUDA) {
      const bool native_enabled = native::cuda::native_reduction_enabled();
      const bool native_strict = native::cuda::native_reduction_strict();
      const bool route_supported = native::cuda::supports_sum_reduction(aa, dim);
      if (native_enabled && route_supported) {
        if (!native::cuda::run_sum_reduction(aa, dim, out)) {
          PLUSS_FAIL("sum(dim): native CUDA reduction kernel launch failed");
        }
        auto reduced = maybe_keepdim_(out, aa.sizes(), dim, keepdim);
        if (series_tape::recording_enabled() && series_tape::tracks_slope(a)) {
          const auto norm_dim = dim;
          auto link = std::make_shared<series_tape::SourceLink>();
          link->op_name = "sum(dim)";
          link->parents = {a};
          link->higher_order_support = series_tape::HigherOrderSupport::Traceable;
          link->propagate = [a, norm_dim, keepdim](const Series& out_sens) {
            Series shaped = out_sens;
            if (!keepdim) {
              shaped = shaped.unsqueeze(norm_dim);
            }
            shaped = shaped.expand(a.sizes(), true);
            const Series ga = pluss::codem::factory::ones(a.sizes(), a.scalar_type()).to(a.platform()).mul(shaped);
            series_tape::accumulate_sensitivity(a, ga);
          };
          series_tape::bind_source_link(reduced, std::move(link));
        }
        return reduced;
      }
      (void)cuda_route_or_bridge_(
          "sum(dim)",
          native_enabled,
          native_strict,
          route_supported,
          [&]() { return aa; });
    } else {
      require_backend_dispatch_supported_(aa.platform(), "sum(dim)");
    }
  }
  if (dense_transpose_cpu(aa)) native::cpu::sum_dim(aa.transpose(0,1), 1-dim, out);
  else native::cpu::sum_dim(aa, dim, out);
  auto reduced = maybe_keepdim_(out, aa.sizes(), dim, keepdim);
  if (series_tape::recording_enabled() && series_tape::tracks_slope(a)) {
    const auto norm_dim = dim;
    auto link = std::make_shared<series_tape::SourceLink>();
    link->op_name = "sum(dim)";
    link->parents = {a};
    link->higher_order_support = series_tape::HigherOrderSupport::Traceable;
    link->propagate = [a, norm_dim, keepdim](const Series& out_sens) {
      Series shaped = out_sens;
      if (!keepdim) {
        shaped = shaped.unsqueeze(norm_dim);
      }
      shaped = shaped.expand(a.sizes(), true);
      const Series ga = pluss::codem::factory::ones(a.sizes(), a.scalar_type()).to(a.platform()).mul(shaped);
      series_tape::accumulate_sensitivity(a, ga);
    };
    series_tape::bind_source_link(reduced, std::move(link));
  }
  return reduced;
}

Series prod(const Series& a) {
  if (cpu_fp8(a)) return prod(a.to(ScalarType::Float32));
  PLUSS_CHECK(a.defined(), "prod: undefined");
  if ((a.scalar_type() == ScalarType::Bool || (dtype_of(a.scalar_type()).is_integral() &&
      a.scalar_type() != ScalarType::Int64 && a.scalar_type() != ScalarType::UInt64)))
    return prod(a.to(ScalarType::Int64));  // integer sums and products return int64, as in ATen
  if (a.dim() == 0) {
    Series out = a.clone();
    maybe_link_unary_op_(out, a, [](const Series& g) { return g; });
    return out;
  }
  Series cur = a.contiguous();
  if (cur.platform() != Platform::CPU) {
    if (cur.platform() == Platform::MPS) {
      for (std::int64_t d = static_cast<std::int64_t>(cur.dim()) - 1; d >= 0; --d) {
        cur = prod(cur, d, false);
      }
      return cur;
    }
    if (cur.platform() == Platform::CUDA) {
      const bool native_enabled = native::cuda::native_reduction_enabled();
      const bool native_strict = native::cuda::native_reduction_strict();
      const bool route_supported = native::cuda::supports_prod_reduction(cur);
      if (native_enabled && route_supported) {
        Series out = pluss::codem::factory::empty({}, cur.scalar_type(), cur.platform());
        if (!native::cuda::run_prod_reduction(cur, out)) {
          PLUSS_FAIL("prod: native CUDA reduction kernel launch failed");
        }
        return out;
      }
      (void)cuda_route_or_bridge_(
          "prod",
          native_enabled,
          native_strict,
          route_supported,
          [&]() { return cur; });
    } else {
      require_backend_dispatch_supported_(cur.platform(), "prod");
    }
  }
  // prod_all CPU path: reduce sequentially using dim kernel.
  for (std::int64_t d = (std::int64_t)cur.dim()-1; d>=0; --d) cur = prod(cur, d, false);
  return cur;
}

Series prod(const Series& a, std::int64_t dim, bool keepdim) {
  if (cpu_fp8(a)) return prod(a.to(ScalarType::Float32), dim, keepdim);
  PLUSS_CHECK(a.defined(), "prod: undefined");
  if ((a.scalar_type() == ScalarType::Bool || (dtype_of(a.scalar_type()).is_integral() &&
      a.scalar_type() != ScalarType::Int64 && a.scalar_type() != ScalarType::UInt64)))
    return prod(a.to(ScalarType::Int64), dim, keepdim);  // integer sums and products return int64, as in ATen
  if (a.dim() == 0) {
    Series out = a.clone();
    maybe_link_unary_op_(out, a, [](const Series& g) { return g; });
    return out;
  }
  auto aa = a.contiguous();
  if (mps_exact_int_(aa) && aa.numel() > 0 && !series_tape::tracks_slope(aa)) {
    return mps_int_reduce_dim_(aa, dim, keepdim, [](const Series& l, const Series& r) { return mul(l, r); });
  }
  const auto nd = aa.dim();
  if (dim < 0) dim += nd;
  auto out_sizes = out_sizes_for_reduce_(aa.sizes(), dim, false);
  Series out = pluss::codem::factory::empty(out_sizes, aa.scalar_type(), aa.platform());
  const auto link_prod_dim_ = [&](Series result) -> Series {
    maybe_link_unary_op_(result, a, "prod",
        [a, dim, keepdim](const Series& g) { return prod_dim_backward_(g, a, dim, keepdim); });
    return result;
  };
  if (aa.platform() != Platform::CPU && dtype_of(aa.scalar_type()).is_complex()) {
    // No complex product reduction on the GPU: multiply the slices along the axis with the complex multiply it does have.
    const std::int64_t count = aa.size(dim);
    Series acc = count == 0 ? pluss::codem::factory::ones(out_sizes, aa.scalar_type()).to(aa.platform()) : aa.select(dim, 0).contiguous();
    for (std::int64_t k = 1; k < count; ++k) acc = acc.mul(aa.select(dim, k).contiguous());
    return link_prod_dim_(maybe_keepdim_(acc, aa.sizes(), dim, keepdim));
  }
  if (aa.platform() != Platform::CPU) {
    if (aa.platform() == Platform::MPS) {
      if (native::mps::supports_prod_dim(aa.scalar_type())) {
        native::mps::prod_dim(aa, dim, out);
        return link_prod_dim_(maybe_keepdim_(out, aa.sizes(), dim, keepdim));
      }
      const bool supports_f32 = native::mps::supports_prod_dim(ScalarType::Float32);
      require_mps_support_or_policy_(supports_f32, "prod(dim)");
      if (supports_f32) {
        const Series aa_f = aa.to(ScalarType::Float32).contiguous();
        Series out_f = pluss::codem::factory::empty(out_sizes, ScalarType::Float32, aa.platform());
        native::mps::prod_dim(aa_f, dim, out_f);
        out = out_f.to(aa.scalar_type());
      } else {
        native::cpu::prod_dim(aa, dim, out);
      }
      return link_prod_dim_(maybe_keepdim_(out, aa.sizes(), dim, keepdim));
    }
    if (aa.platform() == Platform::CUDA) {
      const bool native_enabled = native::cuda::native_reduction_enabled();
      const bool native_strict = native::cuda::native_reduction_strict();
      const bool route_supported = native::cuda::supports_prod_reduction(aa, dim);
      if (native_enabled && route_supported) {
        if (!native::cuda::run_prod_reduction(aa, dim, out)) {
          PLUSS_FAIL("prod(dim): native CUDA reduction kernel launch failed");
        }
        return link_prod_dim_(maybe_keepdim_(out, aa.sizes(), dim, keepdim));
      }
      (void)cuda_route_or_bridge_(
          "prod(dim)",
          native_enabled,
          native_strict,
          route_supported,
          [&]() { return aa; });
    } else {
      require_backend_dispatch_supported_(aa.platform(), "prod(dim)");
    }
  }
  native::cpu::prod_dim(aa, dim, out);
  return link_prod_dim_(maybe_keepdim_(out, aa.sizes(), dim, keepdim));
}

Series mean(const Series& a) {
  PLUSS_CHECK(a.defined(), "mean: undefined");
  if (a.dim() == 0) {
    Series out = a.clone();
    maybe_link_unary_op_(out, a, [](const Series& g) { return g; });
    return out;
  }
  auto aa = a.contiguous();
  if (aa.platform() != Platform::CPU) {
    if (aa.platform() == Platform::MPS || dtype_of(aa.scalar_type()).is_complex()) {  // the sum, divided by the count
      Series s = sum(aa);
      const auto st = aa.scalar_type();
      if (st == ScalarType::Bool || dtype_of(st).is_integral()) {
        s = s.to(ScalarType::Float32);
      }
      return div(s, scalar_like_(s, static_cast<double>(aa.numel())));
    }
    if (aa.platform() == Platform::CUDA) {
      const bool native_enabled = native::cuda::native_reduction_enabled();
      const bool native_strict = native::cuda::native_reduction_strict();
      const bool route_supported = native::cuda::supports_mean_reduction(aa);
      if (native_enabled && route_supported) {
        Series out = pluss::codem::factory::empty({}, aa.scalar_type(), aa.platform());
        if (!native::cuda::run_mean_reduction(aa, out)) {
          PLUSS_FAIL("mean: native CUDA reduction kernel launch failed");
        }
        if (series_tape::recording_enabled() && series_tape::tracks_slope(a)) {
          const double inv_n = 1.0 / static_cast<double>(a.numel());
          auto link = std::make_shared<series_tape::SourceLink>();
          link->op_name = "mean";
          link->parents = {a};
          link->higher_order_support = series_tape::HigherOrderSupport::ConstantJacobian;
          link->propagate = [a, inv_n](const Series& out_sens) {
            const Series ga = pluss::codem::factory::ones(a.sizes(), a.scalar_type()).to(a.platform()).mul(out_sens).mul(inv_n);
            series_tape::accumulate_sensitivity(a, ga);
          };
          series_tape::bind_source_link(out, std::move(link));
        }
        return out;
      }
      (void)cuda_route_or_bridge_(
          "mean",
          native_enabled,
          native_strict,
          route_supported,
          [&]() { return aa; });
    } else {
      require_backend_dispatch_supported_(aa.platform(), "mean");
    }
  }
  // mean_all kernel exists for float32/64/16/bf16 in Patch40 expand; for others, promote to float32.
  ScalarType dt = aa.scalar_type();
  if (dt != ScalarType::Float64 && dt != ScalarType::Float32 && dt != ScalarType::Float16 && dt != ScalarType::BFloat16 && dt != ScalarType::Complex64 && dt != ScalarType::Complex128) {
    aa = aa.to(ScalarType::Float32);
    dt = ScalarType::Float32;
  }
  Series out = pluss::codem::factory::empty({}, dt, aa.platform());
  native::cpu::mean_all(aa, out);
  if (series_tape::recording_enabled() && series_tape::tracks_slope(a)) {
    const double inv_n = 1.0 / static_cast<double>(a.numel());
    auto link = std::make_shared<series_tape::SourceLink>();
    link->op_name = "mean";
    link->parents = {a};
    link->higher_order_support = series_tape::HigherOrderSupport::ConstantJacobian;
    link->propagate = [a, inv_n](const Series& out_sens) {
      const Series ga = pluss::codem::factory::ones(a.sizes(), a.scalar_type()).to(a.platform()).mul(out_sens).mul(inv_n);
      series_tape::accumulate_sensitivity(a, ga);
    };
    series_tape::bind_source_link(out, std::move(link));
  }
  return out;
}

Series mean(const Series& a, std::int64_t dim, bool keepdim) {
  PLUSS_CHECK(a.defined(), "mean: undefined");
  if (a.dim() == 0) {
    Series out = a.clone();
    maybe_link_unary_op_(out, a, [](const Series& g) { return g; });
    return out;
  }
  // mean = sum / reduce_n, for float types; for integral, promote to float32
  Series aa = dense_transpose_cpu(a) ? a : a.contiguous();
  const auto nd = aa.dim();
  if (dim < 0) dim += nd;
  PLUSS_CHECK(dim >= 0 && dim < nd, "reduce: dim out of range");
  const auto reduce_n = aa.sizes()[(std::size_t)dim];
  if (aa.platform() != Platform::CPU) {
    if (aa.platform() == Platform::MPS || dtype_of(aa.scalar_type()).is_complex()) {  // the sum, divided by the count
      Series s = sum(aa, dim, keepdim);
      const auto st = aa.scalar_type();
      if (st == ScalarType::Bool || dtype_of(st).is_integral()) {
        s = s.to(ScalarType::Float32);
      }
      return div(s, scalar_like_(s, static_cast<double>(reduce_n)));
    }
    if (aa.platform() == Platform::CUDA) {
      const bool native_enabled = native::cuda::native_reduction_enabled();
      const bool native_strict = native::cuda::native_reduction_strict();
      const bool route_supported = native::cuda::supports_mean_reduction(aa, dim);
      if (native_enabled && route_supported) {
        auto out_sizes = out_sizes_for_reduce_(aa.sizes(), dim, false);
        Series out = pluss::codem::factory::empty(out_sizes, aa.scalar_type(), aa.platform());
        if (!native::cuda::run_mean_reduction(aa, dim, out)) {
          PLUSS_FAIL("mean(dim): native CUDA reduction kernel launch failed");
        }
        Series reduced = maybe_keepdim_(out, aa.sizes(), dim, keepdim);
        if (series_tape::recording_enabled() && series_tape::tracks_slope(a)) {
          const auto norm_dim = dim;
          const double inv_n = 1.0 / static_cast<double>(reduce_n);
          auto link = std::make_shared<series_tape::SourceLink>();
          link->op_name = "mean(dim)";
          link->parents = {a};
          link->higher_order_support = series_tape::HigherOrderSupport::ConstantJacobian;
          link->propagate = [a, norm_dim, keepdim, inv_n](const Series& out_sens) {
            Series shaped = out_sens;
            if (!keepdim) {
              shaped = shaped.unsqueeze(norm_dim);
            }
            shaped = shaped.expand(a.sizes(), true);
            const Series ga = pluss::codem::factory::ones(a.sizes(), a.scalar_type()).to(a.platform()).mul(shaped).mul(inv_n);
            series_tape::accumulate_sensitivity(a, ga);
          };
          series_tape::bind_source_link(reduced, std::move(link));
        }
        return reduced;
      }
      (void)cuda_route_or_bridge_(
          "mean(dim)",
          native_enabled,
          native_strict,
          route_supported,
          [&]() { return aa; });
    } else {
      require_backend_dispatch_supported_(aa.platform(), "mean(dim)");
    }
  }

  ScalarType dt = aa.scalar_type();
  if (dt != ScalarType::Float64 && dt != ScalarType::Float32 && dt != ScalarType::Float16 && dt != ScalarType::BFloat16 && dt != ScalarType::Complex64 && dt != ScalarType::Complex128) {
    aa = aa.to(ScalarType::Float32);
    dt = ScalarType::Float32;
  }
  Series s;
  if (dt==ScalarType::Float32 || dt==ScalarType::Float64) {
    auto shape=out_sizes_for_reduce_(aa.sizes(),dim,false);
    Series out=factory::empty(shape,dt,aa.platform());
    if (dense_transpose_cpu(aa)) native::cpu::mean_dim_float(aa.transpose(0,1),1-dim,out);
    else native::cpu::mean_dim_float(aa,dim,out);
    s=maybe_keepdim_(out,aa.sizes(),dim,keepdim);
  } else {
    auto shape=out_sizes_for_reduce_(aa.sizes(),dim,false);
    Series out=factory::empty(shape,dt,aa.platform());
    std::int64_t stride=1;
    for (auto k=dim+1;k<aa.dim();++k) stride*=aa.size(k);
    native::cpu::mean_other(aa.contiguous(),out,reduce_n,stride);
    s=maybe_keepdim_(out,aa.sizes(),dim,keepdim);
  }
  if (series_tape::recording_enabled() && series_tape::tracks_slope(a)) {
    const auto norm_dim = dim;
    const double inv_n = 1.0 / static_cast<double>(reduce_n);
    auto link = std::make_shared<series_tape::SourceLink>();
    link->op_name = "mean(dim)";
    link->parents = {a};
    link->higher_order_support = series_tape::HigherOrderSupport::ConstantJacobian;
    link->propagate = [a, norm_dim, keepdim, inv_n](const Series& out_sens) {
      Series shaped = out_sens;
      if (!keepdim) {
        shaped = shaped.unsqueeze(norm_dim);
      }
      shaped = shaped.expand(a.sizes(), true);
      const Series ga = pluss::codem::factory::ones(a.sizes(), a.scalar_type()).to(a.platform()).mul(shaped).mul(inv_n);
      series_tape::accumulate_sensitivity(a, ga);
    };
    series_tape::bind_source_link(s, std::move(link));
  }
  return s;
}

Series amax(const Series& a) {
  PLUSS_CHECK(a.defined(), "amax: undefined");
  if (a.dim() == 0) {
    Series out = a.clone();
    maybe_link_unary_op_(out, a, "amax", [](const Series& g) { return g; });
    return out;
  }
  PLUSS_CHECK(a.numel() > 0, "amax: an empty Series has no maximum. Check numel() before asking for one.");
  PLUSS_CHECK(a.platform()==Platform::CPU || !a.dtype().is_complex(),
              "amax: complex extrema currently require CPU storage");
  if (mps_exact_int_(a) && a.numel() > 0 && !series_tape::tracks_slope(a)) {
    return mps_int_reduce_dim_(a.reshape({a.numel()}), 0, false, [](const Series& l, const Series& r) { return maximum(l, r); });
  }
  const bool track_input = series_tape::recording_enabled() && series_tape::tracks_slope(a);
  Series out = pluss::series::undefined();
  {
    series_tape::DisableGrad no_grad;
    if (a.platform() != Platform::CPU) {
      if (a.platform() == Platform::MPS) {
        // handled by per-dim path below
      } else if (a.platform() == Platform::CUDA) {
        const bool native_enabled = native::cuda::native_reduction_enabled();
        const bool native_strict = native::cuda::native_reduction_strict();
        const bool route_supported = native::cuda::supports_ordered_extrema_reduction(a);
        if (native_enabled && route_supported) {
          out = pluss::codem::factory::empty({}, a.scalar_type(), a.platform());
          if (!native::cuda::run_amax_reduction(a.contiguous(), out)) {
            PLUSS_FAIL("amax: native CUDA reduction kernel launch failed");
          }
        } else {
          (void)cuda_route_or_bridge_(
              "amax",
              native_enabled,
              native_strict,
              route_supported,
              [&]() { return a; });
        }
      } else {
        require_backend_dispatch_supported_(a.platform(), "amax");
      }
    }
    if (!out.defined()) {
      Series cur = a.contiguous();
      if (cur.platform()==Platform::CPU && cur.dim()>1)
        cur = cur.reshape({cur.numel()});
      for (std::int64_t d = (std::int64_t)cur.dim()-1; d>=0; --d) cur = amax(cur, d, false);
      out = cur;
    }
  }
  if (track_input) maybe_link_extrema_all_reduce_(out, a, out, "amax");
  return out;
}

Series amax(const Series& a, std::int64_t dim, bool keepdim) {
  PLUSS_CHECK(a.platform()==Platform::CPU || !a.dtype().is_complex(),
              "amax: complex extrema currently require CPU storage");

  PLUSS_CHECK(a.defined(), "amax: undefined");
  if (a.dim() == 0) return a.clone();
  auto aa = dense_transpose_cpu(a) ? a : a.contiguous();
  {
    const std::int64_t rank = aa.dim();
    const std::int64_t axis = dim < 0 ? dim + rank : dim;
    PLUSS_CHECK(axis < 0 || axis >= rank || aa.size(axis) > 0,
                "amax: the dimension has size 0, so it has no maximum. Check size(dim) before asking for one.");
  }
  if (mps_exact_int_(aa) && aa.numel() > 0 && !series_tape::tracks_slope(aa)) {
    return mps_int_reduce_dim_(aa, dim, keepdim, [](const Series& l, const Series& r) { return maximum(l, r); });
  }
  const auto nd = aa.dim();
  if (dim < 0) dim += nd;
  auto out_sizes = out_sizes_for_reduce_(aa.sizes(), dim, false);
  Series out = pluss::codem::factory::empty(out_sizes, aa.scalar_type(), aa.platform());
  if (aa.platform() != Platform::CPU) {
    if (aa.platform() == Platform::MPS) {
      if (native::mps::supports_amax_amin_dim(aa.scalar_type())) {
        native::mps::amax_dim(aa, dim, out);
        Series reduced = maybe_keepdim_(out, aa.sizes(), dim, keepdim);
        maybe_link_extrema_reduce_(reduced, a, reduced, dim, keepdim, "amax(dim)");
        return reduced;
      }
      const bool supports_f32 = native::mps::supports_amax_amin_dim(ScalarType::Float32);
      require_mps_support_or_policy_(supports_f32, "amax(dim)");
      if (supports_f32) {
        const Series aa_f = aa.to(ScalarType::Float32).contiguous();
        Series out_f = pluss::codem::factory::empty(out_sizes, ScalarType::Float32, aa.platform());
        native::mps::amax_dim(aa_f, dim, out_f);
        out = out_f.to(aa.scalar_type());
      } else {
        native::cpu::amax_dim(aa, dim, out);
      }
      Series reduced = maybe_keepdim_(out, aa.sizes(), dim, keepdim);
      maybe_link_extrema_reduce_(reduced, a, reduced, dim, keepdim, "amax(dim)");
      return reduced;
    }
    if (aa.platform() == Platform::CUDA) {
      const bool native_enabled = native::cuda::native_reduction_enabled();
      const bool native_strict = native::cuda::native_reduction_strict();
      const bool route_supported = native::cuda::supports_ordered_extrema_reduction(aa, dim);
      if (native_enabled && route_supported) {
        if (!native::cuda::run_amax_reduction(aa, dim, out)) {
          PLUSS_FAIL("amax(dim): native CUDA reduction kernel launch failed");
        }
        Series reduced = maybe_keepdim_(out, aa.sizes(), dim, keepdim);
        maybe_link_extrema_reduce_(reduced, a, reduced, dim, keepdim, "amax(dim)");
        return reduced;
      }
      (void)cuda_route_or_bridge_(
          "amax(dim)",
          native_enabled,
          native_strict,
          route_supported,
          [&]() { return aa; });
    } else {
      require_backend_dispatch_supported_(aa.platform(), "amax(dim)");
    }
  }
  if (dense_transpose_cpu(aa)) native::cpu::amax_dim(aa.transpose(0,1), 1-dim, out);
  else native::cpu::amax_dim(aa, dim, out);
  Series reduced = maybe_keepdim_(out, aa.sizes(), dim, keepdim);
  maybe_link_extrema_reduce_(reduced, a, reduced, dim, keepdim, "amax(dim)");
  return reduced;
}

Series amin(const Series& a) {
  PLUSS_CHECK(a.defined(), "amin: undefined");
  if (a.dim() == 0) {
    Series out = a.clone();
    maybe_link_unary_op_(out, a, "amin", [](const Series& g) { return g; });
    return out;
  }
  PLUSS_CHECK(a.numel() > 0, "amin: an empty Series has no minimum. Check numel() before asking for one.");
  PLUSS_CHECK(a.platform()==Platform::CPU || !a.dtype().is_complex(),
              "amin: complex extrema currently require CPU storage");
  if (mps_exact_int_(a) && a.numel() > 0 && !series_tape::tracks_slope(a)) {
    return mps_int_reduce_dim_(a.reshape({a.numel()}), 0, false, [](const Series& l, const Series& r) { return minimum(l, r); });
  }
  const bool track_input = series_tape::recording_enabled() && series_tape::tracks_slope(a);
  Series out = pluss::series::undefined();
  {
    series_tape::DisableGrad no_grad;
    if (a.platform() != Platform::CPU) {
      if (a.platform() == Platform::MPS) {
        // handled by per-dim path below
      } else if (a.platform() == Platform::CUDA) {
        const bool native_enabled = native::cuda::native_reduction_enabled();
        const bool native_strict = native::cuda::native_reduction_strict();
        const bool route_supported = native::cuda::supports_ordered_extrema_reduction(a);
        if (native_enabled && route_supported) {
          out = pluss::codem::factory::empty({}, a.scalar_type(), a.platform());
          if (!native::cuda::run_amin_reduction(a.contiguous(), out)) {
            PLUSS_FAIL("amin: native CUDA reduction kernel launch failed");
          }
        } else {
          (void)cuda_route_or_bridge_(
              "amin",
              native_enabled,
              native_strict,
              route_supported,
              [&]() { return a; });
        }
      } else {
        require_backend_dispatch_supported_(a.platform(), "amin");
      }
    }
    if (!out.defined()) {
      Series cur = a.contiguous();
      if (cur.platform()==Platform::CPU && cur.dim()>1)
        cur = cur.reshape({cur.numel()});
      for (std::int64_t d = (std::int64_t)cur.dim()-1; d>=0; --d) cur = amin(cur, d, false);
      out = cur;
    }
  }
  if (track_input) maybe_link_extrema_all_reduce_(out, a, out, "amin");
  return out;
}
Series amin(const Series& a, std::int64_t dim, bool keepdim) {
  PLUSS_CHECK(a.platform()==Platform::CPU || !a.dtype().is_complex(),
              "amin: complex extrema currently require CPU storage");

  PLUSS_CHECK(a.defined(), "amin: undefined");
  if (a.dim() == 0) return a.clone();
  auto aa = dense_transpose_cpu(a) ? a : a.contiguous();
  {
    const std::int64_t rank = aa.dim();
    const std::int64_t axis = dim < 0 ? dim + rank : dim;
    PLUSS_CHECK(axis < 0 || axis >= rank || aa.size(axis) > 0,
                "amin: the dimension has size 0, so it has no minimum. Check size(dim) before asking for one.");
  }
  if (mps_exact_int_(aa) && aa.numel() > 0 && !series_tape::tracks_slope(aa)) {
    return mps_int_reduce_dim_(aa, dim, keepdim, [](const Series& l, const Series& r) { return minimum(l, r); });
  }
  const auto nd = aa.dim();
  if (dim < 0) dim += nd;
  auto out_sizes = out_sizes_for_reduce_(aa.sizes(), dim, false);
  Series out = pluss::codem::factory::empty(out_sizes, aa.scalar_type(), aa.platform());
  if (aa.platform() != Platform::CPU) {
    if (aa.platform() == Platform::MPS) {
      if (native::mps::supports_amax_amin_dim(aa.scalar_type())) {
        native::mps::amin_dim(aa, dim, out);
        Series reduced = maybe_keepdim_(out, aa.sizes(), dim, keepdim);
        maybe_link_extrema_reduce_(reduced, a, reduced, dim, keepdim, "amin(dim)");
        return reduced;
      }
      const bool supports_f32 = native::mps::supports_amax_amin_dim(ScalarType::Float32);
      require_mps_support_or_policy_(supports_f32, "amin(dim)");
      if (supports_f32) {
        const Series aa_f = aa.to(ScalarType::Float32).contiguous();
        Series out_f = pluss::codem::factory::empty(out_sizes, ScalarType::Float32, aa.platform());
        native::mps::amin_dim(aa_f, dim, out_f);
        out = out_f.to(aa.scalar_type());
      } else {
        native::cpu::amin_dim(aa, dim, out);
      }
      Series reduced = maybe_keepdim_(out, aa.sizes(), dim, keepdim);
      maybe_link_extrema_reduce_(reduced, a, reduced, dim, keepdim, "amin(dim)");
      return reduced;
    }
    if (aa.platform() == Platform::CUDA) {
      const bool native_enabled = native::cuda::native_reduction_enabled();
      const bool native_strict = native::cuda::native_reduction_strict();
      const bool route_supported = native::cuda::supports_ordered_extrema_reduction(aa, dim);
      if (native_enabled && route_supported) {
        if (!native::cuda::run_amin_reduction(aa, dim, out)) {
          PLUSS_FAIL("amin(dim): native CUDA reduction kernel launch failed");
        }
        Series reduced = maybe_keepdim_(out, aa.sizes(), dim, keepdim);
        maybe_link_extrema_reduce_(reduced, a, reduced, dim, keepdim, "amin(dim)");
        return reduced;
      }
      (void)cuda_route_or_bridge_(
          "amin(dim)",
          native_enabled,
          native_strict,
          route_supported,
          [&]() { return aa; });
    } else {
      require_backend_dispatch_supported_(aa.platform(), "amin(dim)");
    }
  }
  if (dense_transpose_cpu(aa)) native::cpu::amin_dim(aa.transpose(0,1), 1-dim, out);
  else native::cpu::amin_dim(aa, dim, out);
  Series reduced = maybe_keepdim_(out, aa.sizes(), dim, keepdim);
  maybe_link_extrema_reduce_(reduced, a, reduced, dim, keepdim, "amin(dim)");
  return reduced;
}

Series all(const Series& a) {
  PLUSS_CHECK(a.defined(), "all: undefined");
  if (a.platform()==Platform::CPU) {
    auto flat=a.contiguous().reshape({a.numel()});
    return all(flat,0,false);
  }
  if (a.dim()==0) return a.to(ScalarType::Bool);
  Series cur = a.to(ScalarType::Bool).contiguous();
  for (std::int64_t d=(std::int64_t)cur.dim()-1; d>=0; --d) cur = all(cur, d, false);
  return cur;
}
Series all(const Series& a, std::int64_t dim, bool keepdim) {
  PLUSS_CHECK(a.defined(), "all: undefined");
  if (a.dim()==0) return all(a);
  auto aa = a.platform()==Platform::CPU ? a.contiguous() : a.to(ScalarType::Bool).contiguous();
  const auto nd = aa.dim();
  if (dim < 0) dim += nd;
  auto out_sizes = out_sizes_for_reduce_(aa.sizes(), dim, false);
  Series out = pluss::codem::factory::empty(out_sizes, ScalarType::Bool, aa.platform());
  if (aa.platform() != Platform::CPU) {
    if (aa.platform() == Platform::MPS && native::mps::supports_all_any_dim(aa.scalar_type())) {
      native::mps::all_dim(aa, dim, out);
      return maybe_keepdim_(out, aa.sizes(), dim, keepdim);
    }
    if (aa.platform() == Platform::CUDA) {
      const bool native_enabled = native::cuda::native_reduction_enabled();
      const bool native_strict = native::cuda::native_reduction_strict();
      const bool route_supported = native::cuda::supports_logical_reduction(aa, dim);
      if (native_enabled && route_supported) {
        if (!native::cuda::run_all_reduction(aa, dim, out)) {
          PLUSS_FAIL("all(dim): native CUDA reduction kernel launch failed");
        }
        return maybe_keepdim_(out, aa.sizes(), dim, keepdim);
      }
      (void)cuda_route_or_bridge_(
          "all(dim)",
          native_enabled,
          native_strict,
          route_supported,
          [&]() { return aa; });
    } else {
      require_backend_dispatch_supported_(aa.platform(), "all(dim)");
    }
  }
  native::cpu::all_dim(aa, dim, out);
  return maybe_keepdim_(out, aa.sizes(), dim, keepdim);
}

Series any(const Series& a) {
  PLUSS_CHECK(a.defined(), "any: undefined");
  if (a.platform()==Platform::CPU) {
    auto flat=a.contiguous().reshape({a.numel()});
    return any(flat,0,false);
  }
  if (a.dim()==0) return a.to(ScalarType::Bool);
  Series cur = a.to(ScalarType::Bool).contiguous();
  for (std::int64_t d=(std::int64_t)cur.dim()-1; d>=0; --d) cur = any(cur, d, false);
  return cur;
}
Series any(const Series& a, std::int64_t dim, bool keepdim) {
  PLUSS_CHECK(a.defined(), "any: undefined");
  if (a.dim()==0) return any(a);
  auto aa = a.platform()==Platform::CPU ? a.contiguous() : a.to(ScalarType::Bool).contiguous();
  const auto nd = aa.dim();
  if (dim < 0) dim += nd;
  auto out_sizes = out_sizes_for_reduce_(aa.sizes(), dim, false);
  Series out = pluss::codem::factory::empty(out_sizes, ScalarType::Bool, aa.platform());
  if (aa.platform() != Platform::CPU) {
    if (aa.platform() == Platform::MPS && native::mps::supports_all_any_dim(aa.scalar_type())) {
      native::mps::any_dim(aa, dim, out);
      return maybe_keepdim_(out, aa.sizes(), dim, keepdim);
    }
    if (aa.platform() == Platform::CUDA) {
      const bool native_enabled = native::cuda::native_reduction_enabled();
      const bool native_strict = native::cuda::native_reduction_strict();
      const bool route_supported = native::cuda::supports_logical_reduction(aa, dim);
      if (native_enabled && route_supported) {
        if (!native::cuda::run_any_reduction(aa, dim, out)) {
          PLUSS_FAIL("any(dim): native CUDA reduction kernel launch failed");
        }
        return maybe_keepdim_(out, aa.sizes(), dim, keepdim);
      }
      (void)cuda_route_or_bridge_(
          "any(dim)",
          native_enabled,
          native_strict,
          route_supported,
          [&]() { return aa; });
    } else {
      require_backend_dispatch_supported_(aa.platform(), "any(dim)");
    }
  }
  native::cpu::any_dim(aa, dim, out);
  return maybe_keepdim_(out, aa.sizes(), dim, keepdim);
}

Series argmax(const Series& a) {
  PLUSS_CHECK(a.defined(), "argmax: undefined");
  Series flat = a.contiguous().reshape({a.numel()});
  return argmax(flat, 0, false);
}

Series argmax(const Series& a, std::int64_t dim, bool keepdim) {
  PLUSS_CHECK(a.defined(), "argmax: undefined");
  if (a.platform() == Platform::MPS) {
    if (a.dim() == 0) {
      return pluss::codem::factory::full({}, 0.0, ScalarType::Int64).to(a.platform());
    }
    auto aa = a.contiguous();
    const auto nd = aa.dim();
    if (dim < 0) dim += nd;
    PLUSS_CHECK(dim >= 0 && dim < nd, "argmax: dim out of range");
    PLUSS_CHECK(aa.sizes()[(std::size_t)dim] > 0, "argmax: cannot reduce an empty dimension");
    auto out_sizes = out_sizes_for_reduce_(aa.sizes(), dim, false);
    Series out = pluss::codem::factory::empty(out_sizes, ScalarType::Int64, aa.platform());
    if (native::mps::supports_argmax_argmin_dim(aa.scalar_type())) {
      native::mps::argmax_dim(aa, dim, out);
      return maybe_keepdim_(out, aa.sizes(), dim, keepdim);
    }
    const bool supports_f32 = native::mps::supports_argmax_argmin_dim(ScalarType::Float32);
    require_mps_support_or_policy_(supports_f32, "argmax");
    if (supports_f32) {
      native::mps::argmax_dim(aa.to(ScalarType::Float32).contiguous(), dim, out);
      return maybe_keepdim_(out, aa.sizes(), dim, keepdim);
    }
    return native::cpu::argmax(a, dim, keepdim);
  }
  if (a.platform() == Platform::CUDA) {
    if (a.dim() > 0) PLUSS_CHECK((dim < 0 ? dim + a.dim() : dim) >= 0 && (dim < 0 ? dim + a.dim() : dim) < a.dim(), "argmax: dim out of range");
    const bool native_enabled = native::cuda::native_reduction_enabled();
    const bool native_strict = native::cuda::native_reduction_strict();
    const bool route_supported = native::cuda::supports_arg_extrema_reduction(a, dim);
    if (native_enabled && route_supported) {
      if (a.dim() == 0) {
        return pluss::codem::factory::full({}, 0.0, ScalarType::Int64, a.platform());
      }
      auto aa = a.contiguous();
      const auto nd = aa.dim();
      if (dim < 0) dim += nd;
      PLUSS_CHECK(dim >= 0 && dim < nd, "argmax: dim out of range");
      PLUSS_CHECK(aa.sizes()[(std::size_t)dim] > 0, "argmax: cannot reduce an empty dimension");
      auto out_sizes = out_sizes_for_reduce_(aa.sizes(), dim, false);
      Series out = pluss::codem::factory::empty(out_sizes, ScalarType::Int64, aa.platform());
      if (!native::cuda::run_argmax_reduction(aa, dim, out)) {
        PLUSS_FAIL("argmax: native CUDA reduction kernel launch failed");
      }
      return maybe_keepdim_(out, aa.sizes(), dim, keepdim);
    }
    (void)cuda_route_or_bridge_(
        "argmax",
        native_enabled,
        native_strict,
        route_supported,
        [&]() { return a; });
  } else {
    require_backend_dispatch_supported_(a.platform(), "argmax");
  }
  return native::cpu::argmax(a, dim, keepdim);
}
Series argmin(const Series& a) {
  PLUSS_CHECK(a.defined(), "argmin: undefined");
  Series flat = a.contiguous().reshape({a.numel()});
  return argmin(flat, 0, false);
}

Series argmin(const Series& a, std::int64_t dim, bool keepdim) {
  PLUSS_CHECK(a.defined(), "argmin: undefined");
  if (a.platform() == Platform::MPS) {
    if (a.dim() == 0) {
      return pluss::codem::factory::full({}, 0.0, ScalarType::Int64).to(a.platform());
    }
    auto aa = a.contiguous();
    const auto nd = aa.dim();
    if (dim < 0) dim += nd;
    PLUSS_CHECK(dim >= 0 && dim < nd, "argmin: dim out of range");
    PLUSS_CHECK(aa.sizes()[(std::size_t)dim] > 0, "argmin: cannot reduce an empty dimension");
    auto out_sizes = out_sizes_for_reduce_(aa.sizes(), dim, false);
    Series out = pluss::codem::factory::empty(out_sizes, ScalarType::Int64, aa.platform());
    if (native::mps::supports_argmax_argmin_dim(aa.scalar_type())) {
      native::mps::argmin_dim(aa, dim, out);
      return maybe_keepdim_(out, aa.sizes(), dim, keepdim);
    }
    const bool supports_f32 = native::mps::supports_argmax_argmin_dim(ScalarType::Float32);
    require_mps_support_or_policy_(supports_f32, "argmin");
    if (supports_f32) {
      native::mps::argmin_dim(aa.to(ScalarType::Float32).contiguous(), dim, out);
      return maybe_keepdim_(out, aa.sizes(), dim, keepdim);
    }
    return native::cpu::argmin(a, dim, keepdim);
  }
  if (a.platform() == Platform::CUDA) {
    if (a.dim() > 0) PLUSS_CHECK((dim < 0 ? dim + a.dim() : dim) >= 0 && (dim < 0 ? dim + a.dim() : dim) < a.dim(), "argmin: dim out of range");
    const bool native_enabled = native::cuda::native_reduction_enabled();
    const bool native_strict = native::cuda::native_reduction_strict();
    const bool route_supported = native::cuda::supports_arg_extrema_reduction(a, dim);
    if (native_enabled && route_supported) {
      if (a.dim() == 0) {
        return pluss::codem::factory::full({}, 0.0, ScalarType::Int64, a.platform());
      }
      auto aa = a.contiguous();
      const auto nd = aa.dim();
      if (dim < 0) dim += nd;
      PLUSS_CHECK(dim >= 0 && dim < nd, "argmin: dim out of range");
      PLUSS_CHECK(aa.sizes()[(std::size_t)dim] > 0, "argmin: cannot reduce an empty dimension");
      auto out_sizes = out_sizes_for_reduce_(aa.sizes(), dim, false);
      Series out = pluss::codem::factory::empty(out_sizes, ScalarType::Int64, aa.platform());
      if (!native::cuda::run_argmin_reduction(aa, dim, out)) {
        PLUSS_FAIL("argmin: native CUDA reduction kernel launch failed");
      }
      return maybe_keepdim_(out, aa.sizes(), dim, keepdim);
    }
    (void)cuda_route_or_bridge_(
        "argmin",
        native_enabled,
        native_strict,
        route_supported,
        [&]() { return a; });
  } else {
    require_backend_dispatch_supported_(a.platform(), "argmin");
  }
  return native::cpu::argmin(a, dim, keepdim);
}

Series where(const Series& cond, const Series& a, const Series& b) {
  PLUSS_CHECK(cond.defined() && a.defined() && b.defined(), "where: undefined");
  require_same_platform(a, b, "where");
  require_same_platform(a, cond, "where");
  auto shape = SeriesIterator::broadcast_shape(cond.sizes(), SeriesIterator::broadcast_shape(a.sizes(), b.sizes()));
  auto cc = cond;
  auto aa = a;
  auto bb = b;
  ScalarType dt = promote_types(aa.scalar_type(), bb.scalar_type());
  cc = (cc.scalar_type() == ScalarType::Bool) ? cc : cc.to(ScalarType::Bool);
  aa = aa.to(dt);
  bb = bb.to(dt);
  Series out = pluss::codem::factory::empty(shape, dt, a.platform());
  if (a.platform() != Platform::CPU) {
    if (a.platform() == Platform::MPS && native::mps::supports_where(cc.scalar_type(), dt)) {
      native::mps::where(cc.contiguous(), aa.contiguous(), bb.contiguous(), out);
      maybe_link_where_op_(out, cond, a, b);
      return out;
    }
    if (a.platform() == Platform::CUDA) {
      const bool native_enabled = native::cuda::native_elementwise_enabled();
      const bool native_strict = native::cuda::native_elementwise_strict();
      const bool route_supported = native::cuda::supports_where_elementwise(cc, aa, bb);
      if (native_enabled && route_supported) {
        if (!native::cuda::run_where_elementwise(cc.contiguous(), aa.contiguous(), bb.contiguous(), out)) {
          PLUSS_FAIL("where: native CUDA elementwise kernel launch failed");
        }
        maybe_link_where_op_(out, cond, a, b);
        return out;
      }
      return cuda_route_or_bridge_(
          "where",
          native_enabled,
          native_strict,
          route_supported,
          [&]() {
            const Series cc_cpu = cc.to(Platform::CPU).contiguous();
            const Series aa_cpu = aa.to(Platform::CPU).contiguous();
            const Series bb_cpu = bb.to(Platform::CPU).contiguous();
            Series out_cpu = pluss::codem::factory::empty(shape, dt, Platform::CPU);
            native::cpu::where(cc_cpu, aa_cpu, bb_cpu, out_cpu);
            Series out_cuda = out_cpu.to(Platform::CUDA);
            maybe_link_where_op_(out_cuda, cond, a, b);
            return out_cuda;
          });
    }
  }
  const auto cc_exp = cc.expand(shape, true);
  const auto aa_exp = aa.expand(shape, true);
  const auto bb_exp = bb.expand(shape, true);
  native::cpu::where(cc_exp, aa_exp, bb_exp, out);
  maybe_link_where_op_(out, cond, a, b);
  return out;
}

Series clamp(const Series& a, double min, double max) {
  Series out = a.clone();
  clamp_(out, min, max);
  maybe_link_unary_op_(out, a, [a, min, max](const Series& g) {
    const Series min_s = scalar_like_(a, min);
    const Series max_s = scalar_like_(a, max);
    const Series one = scalar_like_(a, 1.0);
    const Series zero = scalar_like_(a, 0.0);
    const Series mask = logical_and(ge(a, min_s), le(a, max_s));
    return mul(g, where(mask, one, zero));
  });
  return out;
}

Series& clamp_(Series& a, double min, double max) {
  PLUSS_CHECK(a.defined(), "clamp_: undefined");
  // min > max is allowed: every element becomes max, as in ATen.
  PLUSS_CHECK(a.scalar_type() != ScalarType::Complex64 && a.scalar_type() != ScalarType::Complex128,
              "clamp_: complex dtype not supported");
  if (a.platform() == Platform::MPS) {
    a = clamp_max(clamp_min(a, min), max);
    return a;
  }
  if (a.platform() == Platform::CUDA) {
    const Series clamped = device_clamp_(a, min, max);
    if (clamped.defined() && native::cuda::run_copy(clamped, a)) return a;
  }
  require_backend_dispatch_supported_(a.platform(), "clamp_");
  auto aa = a.contiguous();
  native::cpu::clamp_inplace(aa, min, max);
  if (a.is_contiguous()) {
    std::memcpy(a.raw_mutable_data(), aa.raw_data(), (std::size_t)(aa.dtype().itemsize * aa.numel()));
    return a;
  }
  PLUSS_FAIL("clamp_: non-contiguous target not supported yet");
}

Series relu(const Series& a) {
  PLUSS_CHECK(a.defined(), "relu: undefined");
  if (a.platform()==Platform::CPU && a.dtype().is_complex()) {
    auto out=factory::empty(a.sizes(),a.scalar_type(),a.platform());
    native::cpu::relu(a,out);
    maybe_link_unary_op_(out,a,"complex_relu",[a](const Series& g) {
      const auto r=real(a),i=imag(a);
      return complex_from_parts(real(g).mul(r.gt(0.).to(r.scalar_type())),
                                imag(g).mul(i.gt(0.).to(i.scalar_type())),a.scalar_type());
    });
    return out;
  }
  PLUSS_CHECK(a.scalar_type() != ScalarType::Complex64 && a.scalar_type() != ScalarType::Complex128,
              "relu: complex dtype not supported");
  if (a.platform()==Platform::CPU && (a.scalar_type()==ScalarType::Bool || dtype_of(a.scalar_type()).is_integral())) {
    if (a.scalar_type()==ScalarType::Int8 || a.scalar_type()==ScalarType::Int16 ||
        a.scalar_type()==ScalarType::Int32 || a.scalar_type()==ScalarType::Int64) {
      auto out=factory::empty(a.sizes(),a.scalar_type(),a.platform());
      native::cpu::relu(a,out);
      return out;
    }
    return a.clone();
  }
  if (a.platform() == Platform::MPS && is_int_value_dtype_(a.scalar_type())) {
    return maximum(a, scalar_like_(a, 0.0));
  }
  if (a.platform() == Platform::MPS) {
    const bool supported =
        native::mps::supports_unary_math(native::mps::UnaryMathOp::Relu, a.scalar_type());
    require_mps_support_or_policy_(supported, "relu");
    if (supported) {
      Series out = pluss::codem::factory::empty(a.sizes(), a.scalar_type(), a.platform());
      native::mps::unary_math(native::mps::UnaryMathOp::Relu, a.contiguous(), out);
      maybe_link_unary_rule_(out, a, "relu", autodiff_unary::Rule::Relu);
      return out;
    }
  }
  if (a.platform() == Platform::CPU &&
      (a.scalar_type()==ScalarType::Float16 || a.scalar_type()==ScalarType::BFloat16 ||
       a.scalar_type() == ScalarType::Float32 || a.scalar_type() == ScalarType::Float64 ||
       a.scalar_type()==ScalarType::Float8E4M3FN || a.scalar_type()==ScalarType::Float8E5M2)) {
    Series out = pluss::codem::factory::empty(a.sizes(), a.scalar_type(), a.platform());
    native::cpu::relu(a, out);  // one pass, no copy of the input first
    maybe_link_unary_rule_(out, a, "relu", autodiff_unary::Rule::Relu);
    return out;
  }
  Series out = a.clone();
  relu_(out);
  maybe_link_unary_rule_(out, a, "relu", autodiff_unary::Rule::Relu);
  return out;
}

Series& relu_(Series& a) {
  PLUSS_CHECK(a.defined(), "relu_: undefined");
  if (a.platform()==Platform::CPU && a.dtype().is_complex()) return a.copy_(relu(a));
  PLUSS_CHECK(a.scalar_type() != ScalarType::Complex64 && a.scalar_type() != ScalarType::Complex128,
              "relu_: complex dtype not supported");
  return clamp_min_(a, 0.0);
}

Series sigmoid(const Series& a) {
  if (a.platform()==Platform::CPU && (a.scalar_type()==ScalarType::Float8E4M3FN ||
      a.scalar_type()==ScalarType::Float8E5M2)) return sigmoid(a.to(ScalarType::Float32));
  if (a.scalar_type() == ScalarType::Bool || dtype_of(a.scalar_type()).is_integral()) return sigmoid(a.to(ScalarType::Float32));
  Series out = pluss::series::undefined();
  if (a.platform()==Platform::CPU &&
      (a.scalar_type()==ScalarType::Complex64 || a.scalar_type()==ScalarType::Complex128 ||
       a.scalar_type()==ScalarType::Float16 || a.scalar_type()==ScalarType::BFloat16 ||
       a.scalar_type()==ScalarType::Float32 || a.scalar_type()==ScalarType::Float64)) {
    out=pluss::codem::factory::empty(a.sizes(),a.scalar_type(),a.platform());
    if (a.numel()) native::cpu::sigmoid(a,out);
  } else {
    series_tape::DisableGrad no_grad;
    const Series one = scalar_like_(a, 1.0);
    out = div(one, add(one, exp(neg(a))));
  }
  maybe_link_unary_rule_(out, a, "sigmoid", autodiff_unary::Rule::Sigmoid);
  return out;
}
Series& sigmoid_(Series& a) {
  a = sigmoid(a);
  return a;
}

Series softplus(const Series& a, double beta, double threshold) {
  PLUSS_CHECK(a.platform()!=Platform::CPU || !dtype_of(a.scalar_type()).is_complex(), "softplus: expected real input");
  if (cpu_fp8(a)) return softplus(a.to(ScalarType::Float32), beta, threshold);
  Series out = pluss::series::undefined();
  {
    series_tape::DisableGrad no_grad;  // see sigmoid() -- forward intermediates are throwaway
    const Series beta_s = scalar_like_(a, beta);
    const Series thresh_s = scalar_like_(a, threshold);
    const Series bz = mul(a, beta_s);
    const Series use_linear = gt(bz, thresh_s);
    const Series smooth = div(log1p(exp(bz)), beta_s);
    out = where(use_linear, a, smooth);
  }
  maybe_link_unary_op_(out, a, [a, beta, threshold](const Series& g) {
    const Series beta_s = scalar_like_(a, beta);
    const Series thresh_s = scalar_like_(a, threshold);
    const Series one = scalar_like_(a, 1.0);
    const Series bz = mul(a, beta_s);
    const Series use_linear = gt(bz, thresh_s);
    const Series smooth_grad = sigmoid(bz);
    return mul(g, where(use_linear, one, smooth_grad));
  });
  return out;
}
Series& softplus_(Series& a, double beta, double threshold) {
  a = softplus(a, beta, threshold);
  return a;
}

Series silu(const Series& a) {
  // x * sigmoid(x); d/dx = s * (1 + x*(1-s)), s = sigmoid(x).
  Series out = pluss::series::undefined();
  {
    series_tape::DisableGrad no_grad;
    out = mul(a, sigmoid(a));
  }
  maybe_link_unary_op_(out, a, "silu", [a](const Series& g) {
    const Series s = sigmoid(a);  // fresh, tracked: keeps ds/dx in the graph for higher order
    const Series one = scalar_like_(a, 1.0);
    return mul(g, mul(s, add(one, mul(a, sub(one, s)))));
  });
  return out;
}
Series& silu_(Series& a) {
  a = silu(a);
  return a;
}

static Series gelu_composed_backward_(const Series& a, const Series& g, bool approximate) {
  const Series half = scalar_like_(a, 0.5);
  const Series one = scalar_like_(a, 1.0);
  if (approximate) {
    const Series three = scalar_like_(a, 3.0);
    const Series c0 = scalar_like_(a, 0.7978845608028654);
    const Series c1 = scalar_like_(a, 0.044715);
    const Series x2 = mul(a, a);
    const Series inner = mul(c0, add(a, mul(c1, mul(x2, a))));
    const Series t = tanh(inner);
    const Series sech2 = sub(one, mul(t, t));
    const Series dudx = mul(c0, add(one, mul(three, mul(c1, x2))));
    const Series term1 = mul(half, add(one, t));
    const Series term2 = mul(mul(half, a), mul(sech2, dudx));
    return mul(g, add(term1, term2));
  }
  const Series inv_sqrt2 = scalar_like_(a, 0.7071067811865475);
  const Series inv_sqrt2pi = scalar_like_(a, 0.3989422804014327);
  const Series neg_half = scalar_like_(a, -0.5);
  const Series cdf = mul(half, add(one, erf(mul(a, inv_sqrt2))));
  const Series pdf = mul(inv_sqrt2pi, exp(mul(neg_half, mul(a, a))));
  return mul(g, add(cdf, mul(a, pdf)));
}

// One pass over a contiguous CPU float tensor for GELU and its gradient: the composed version below makes six full passes
// (and as many allocations) for the value and a dozen for the gradient.
static bool gelu_fused_cpu_supported_(const Series& a) {
  return a.platform() == Platform::CPU &&
         (a.scalar_type() == ScalarType::Float32 || a.scalar_type() == ScalarType::Float64);
}

// y = gelu(x) when grad is undefined, otherwise grad * gelu'(x).
static Series gelu_fused_cpu_(const Series& x, const Series& grad, bool approximate) {
  const Series xc = x.contiguous();
  const Series gc = grad.defined() ? grad.contiguous() : grad;
  Series out = pluss::codem::factory::empty(x.sizes(), x.scalar_type(), x.platform());
  native::cpu::gelu_forward_or_backward(xc,gc,out,approximate);
  return out;
}

Series gelu(const Series& a, bool approximate) {
  PLUSS_CHECK(a.platform()!=Platform::CPU || !dtype_of(a.scalar_type()).is_complex(), "gelu: expected real input");
  if (cpu_fp8(a)) return gelu(a.to(ScalarType::Float32), approximate);
  Series out = pluss::series::undefined();
  const bool fused = gelu_fused_cpu_supported_(a);
  if (fused) {
    out = gelu_fused_cpu_(a, pluss::series::undefined(), approximate);
    maybe_link_unary_op_(out, a, approximate ? "gelu_tanh" : "gelu_exact", [a, approximate](const Series& g) {
      // Plain backward: one pass. When the backward pass is itself recorded (higher-order gradients) the composed
      // expression keeps it differentiable.
      if (!series_tape::recording_enabled() && g.scalar_type() == a.scalar_type() && g.sizes() == a.sizes() &&
          g.platform() == Platform::CPU) {
        return gelu_fused_cpu_(a, g, approximate);
      }
      return gelu_composed_backward_(a, g, approximate);
    });
    return out;
  }
  if (approximate) {
    {
      series_tape::DisableGrad no_grad;
      const Series half = scalar_like_(a, 0.5);
      const Series one = scalar_like_(a, 1.0);
      const Series c0 = scalar_like_(a, 0.7978845608028654); // sqrt(2/pi)
      const Series c1 = scalar_like_(a, 0.044715);
      const Series x2 = mul(a, a);
      const Series x3 = mul(x2, a);
      const Series inner = mul(c0, add(a, mul(c1, x3)));
      out = mul(mul(half, a), add(one, tanh(inner)));
    }
    // u = c0*(x + c1*x^3), t = tanh(u), out = 0.5*x*(1+t)
    // d(out)/dx = 0.5*(1+t) + 0.5*x*(1-t^2)*c0*(1+3*c1*x^2)
    maybe_link_unary_op_(out, a, "gelu_tanh", [a](const Series& g) {
      const Series half = scalar_like_(a, 0.5);
      const Series one = scalar_like_(a, 1.0);
      const Series three = scalar_like_(a, 3.0);
      const Series c0 = scalar_like_(a, 0.7978845608028654);
      const Series c1 = scalar_like_(a, 0.044715);
      const Series x2 = mul(a, a);
      const Series inner = mul(c0, add(a, mul(c1, mul(x2, a))));
      const Series t = tanh(inner);
      const Series sech2 = sub(one, mul(t, t));
      const Series dudx = mul(c0, add(one, mul(three, mul(c1, x2))));
      const Series term1 = mul(half, add(one, t));
      const Series term2 = mul(mul(half, a), mul(sech2, dudx));
      return mul(g, add(term1, term2));
    });
    return out;
  }
  {
    series_tape::DisableGrad no_grad;
    const Series half = scalar_like_(a, 0.5);
    const Series one = scalar_like_(a, 1.0);
    const Series inv_sqrt2 = scalar_like_(a, 0.7071067811865475);
    out = mul(mul(half, a), add(one, erf(mul(a, inv_sqrt2))));
  }
  // out = x*Phi(x); d(out)/dx = Phi(x) + x*phi(x), phi = N(0,1) pdf.
  maybe_link_unary_op_(out, a, "gelu_exact", [a](const Series& g) {
    const Series half = scalar_like_(a, 0.5);
    const Series one = scalar_like_(a, 1.0);
    const Series inv_sqrt2 = scalar_like_(a, 0.7071067811865475);
    const Series inv_sqrt2pi = scalar_like_(a, 0.3989422804014327);
    const Series neg_half = scalar_like_(a, -0.5);
    const Series cdf = mul(half, add(one, erf(mul(a, inv_sqrt2))));
    const Series pdf = mul(inv_sqrt2pi, exp(mul(neg_half, mul(a, a))));
    return mul(g, add(cdf, mul(a, pdf)));
  });
  return out;
}
Series& gelu_(Series& a, bool approximate) {
  a = gelu(a, approximate);
  return a;
}

Series leaky_relu(const Series& a0, double negative_slope) {
  PLUSS_CHECK(a0.platform()!=Platform::CPU || !dtype_of(a0.scalar_type()).is_complex(), "leaky_relu: expected real input");
  if (cpu_fp8(a0)) return leaky_relu(a0.to(ScalarType::Float32), negative_slope);
  // Promote integral/bool input: a fractional negative slope produces
  // non-integers, and a scalar built in the input's own dtype would truncate.
  const Series a = dtype_of(a0.scalar_type()).is_floating()
                       ? a0
                       : a0.to(promote_types(a0.scalar_type(), ScalarType::Float32));
  Series out = pluss::series::undefined();
  {
    series_tape::DisableGrad no_grad;
    const Series zero = scalar_like_(a, 0.0);
    const Series slope = scalar_like_(a, negative_slope);
    out = where(ge(a, zero), a, mul(a, slope));
  }
  maybe_link_unary_op_(out, a, "leaky_relu", [a, negative_slope](const Series& g) {
    const Series zero = scalar_like_(a, 0.0);
    const Series one = scalar_like_(a, 1.0);
    const Series slope = scalar_like_(a, negative_slope);
    // Exactly zero takes the slope, as in torch and TensorFlow (the input counts as non-positive there).
    return mul(g, where(gt(a, zero), one, slope));
  });
  return out;
}
Series& leaky_relu_(Series& a, double negative_slope) {
  a = leaky_relu(a, negative_slope);
  return a;
}

// Matches `at::elu`'s 3-parameter form (also the shared implementation behind
// CELU/SELU): scale*x for x>0, alpha*scale*(exp(input_scale*x)-1) otherwise.
// Was previously only reachable as a 7-node where/mul/sub/exp composite
// behind the untyped invoke("elu", ...) string dispatch (see celu_impl_/
// selu_impl_ in Invoke.cpp, and NodeK's own independent EluImpl duplicate of
// this exact formula) -- now a single fused node like the other activations.
Series elu(const Series& a0, double alpha, double scale, double input_scale) {
  PLUSS_CHECK(a0.platform()!=Platform::CPU || !dtype_of(a0.scalar_type()).is_complex(), "elu: expected real input");
  if (cpu_fp8(a0)) return elu(a0.to(ScalarType::Float32), alpha, scale, input_scale);
  const Series a = dtype_of(a0.scalar_type()).is_floating()
                       ? a0
                       : a0.to(promote_types(a0.scalar_type(), ScalarType::Float32));
  Series out = pluss::series::undefined();
  {
    series_tape::DisableGrad no_grad;
    const Series zero = scalar_like_(a, 0.0);
    const Series pos = mul(a, scale);
    const Series neg = mul(sub(exp(mul(a, input_scale)), 1.0), alpha * scale);
    out = where(gt(a, zero), pos, neg);
  }
  // d/dx = scale for x>0; alpha*scale*input_scale*exp(input_scale*x) for
  // x<=0 (recomputed fresh from `a`, not the DisableGrad-detached forward
  // exp() above, so a second differentiation keeps `a`'s dependency live).
  maybe_link_unary_op_(out, a, "elu", [a, alpha, scale, input_scale](const Series& g) {
    const Series zero = scalar_like_(a, 0.0);
    const Series pos_grad = scalar_like_(a, scale);
    const Series neg_grad = mul(exp(mul(a, input_scale)), alpha * scale * input_scale);
    return mul(g, where(gt(a, zero), pos_grad, neg_grad));
  });
  return out;
}
Series& elu_(Series& a, double alpha, double scale, double input_scale) {
  a = elu(a, alpha, scale, input_scale);
  return a;
}

// CELU(x) = max(0,x) + min(0, alpha*(exp(x/alpha)-1)) is exactly `elu` with
// scale=1, input_scale=1/alpha -- check: pos branch scale*x=x matches
// max(0,x)'s active branch; neg branch alpha*1*(exp((1/alpha)*x)-1) =
// alpha*(exp(x/alpha)-1) matches. Inherits elu's single fused node for free.
Series celu(const Series& a, double alpha) {
  if (cpu_fp8(a)) return celu(a.to(ScalarType::Float32), alpha);
  PLUSS_CHECK(alpha != 0.0, "celu: expected alpha != 0");
  return elu(a, alpha, 1.0, 1.0 / alpha);
}
Series& celu_(Series& a, double alpha) {
  a = celu(a, alpha);
  return a;
}

// SELU is `elu` with the two fixed constants from the original paper.
Series selu(const Series& a) {
  if (cpu_fp8(a)) return selu(a.to(ScalarType::Float32));
  PLUSS_CHECK(!dtype_of(a.scalar_type()).is_complex(),
              "selu: complex input is not supported");
  constexpr double kSeluAlpha = 1.6732632423543772;
  constexpr double kSeluScale = 1.0507009873554805;
  return elu(a, kSeluAlpha, kSeluScale, 1.0);
}
Series& selu_(Series& a) {
  a = selu(a);
  return a;
}

// hardsigmoid(x) = 0 (x<=-3), 1 (x>=3), x/6+0.5 otherwise. Piecewise-constant
// derivative (1/6 on the open interval, 0 outside) -- like leaky_relu, its
// true second derivative is zero a.e., so it carries no useful double-
// backward, unlike hardswish/mish below.
Series hardsigmoid(const Series& a0) {
  PLUSS_CHECK(a0.platform()!=Platform::CPU || !dtype_of(a0.scalar_type()).is_complex(), "hardsigmoid: expected real input");
  if (cpu_fp8(a0)) return hardsigmoid(a0.to(ScalarType::Float32));
  const Series a = dtype_of(a0.scalar_type()).is_floating()
                       ? a0
                       : a0.to(promote_types(a0.scalar_type(), ScalarType::Float32));
  Series out = pluss::series::undefined();
  {
    series_tape::DisableGrad no_grad;
    const Series lo = scalar_like_(a, -3.0);
    const Series hi = scalar_like_(a, 3.0);
    const Series zero = scalar_like_(a, 0.0);
    const Series one = scalar_like_(a, 1.0);
    const Series mid = add(mul(a, 1.0 / 6.0), 0.5);
    out = where(le(a, lo), zero, where(ge(a, hi), one, mid));
  }
  maybe_link_unary_op_(out, a, "hardsigmoid", [a](const Series& g) {
    const Series lo = scalar_like_(a, -3.0);
    const Series hi = scalar_like_(a, 3.0);
    const Series zero = scalar_like_(a, 0.0);
    const Series sixth = scalar_like_(a, 1.0 / 6.0);
    const Series mask = logical_and(gt(a, lo), lt(a, hi));
    return mul(g, where(mask, sixth, zero));
  });
  return out;
}
Series& hardsigmoid_(Series& a) {
  a = hardsigmoid(a);
  return a;
}

// hardswish(x) = 0 (x<=-3), x (x>=3), x*(x+3)/6 otherwise -- the piecewise-
// quadratic-free "cheap swish". Interior derivative (2x+3)/6 is genuinely
// x-dependent (unlike hardsigmoid), so its curvature is real and worth a
// double-backward check.
Series hardswish(const Series& a0) {
  if (cpu_fp8(a0)) return hardswish(a0.to(ScalarType::Float32));
  PLUSS_CHECK(!dtype_of(a0.scalar_type()).is_complex(),
              "hardswish: complex input is not supported");
  const Series a = dtype_of(a0.scalar_type()).is_floating()
                       ? a0
                       : a0.to(promote_types(a0.scalar_type(), ScalarType::Float32));
  Series out = pluss::series::undefined();
  {
    series_tape::DisableGrad no_grad;
    const Series lo = scalar_like_(a, -3.0);
    const Series hi = scalar_like_(a, 3.0);
    const Series zero = scalar_like_(a, 0.0);
    const Series mid = mul(mul(a, add(a, 3.0)), 1.0 / 6.0);
    out = where(isnan(a), a, where(le(a, lo), zero, where(ge(a, hi), a, mid)));
  }
  maybe_link_unary_op_(out, a, "hardswish", [a](const Series& g) {
    const Series lo = scalar_like_(a, -3.0);
    const Series hi = scalar_like_(a, 3.0);
    const Series zero = scalar_like_(a, 0.0);
    const Series one = scalar_like_(a, 1.0);
    const Series mid_grad = mul(add(mul(a, 2.0), 3.0), 1.0 / 6.0);
    return mul(g, where(le(a, lo), zero, where(ge(a, hi), one, mid_grad)));
  });
  return out;
}
Series& hardswish_(Series& a) {
  a = hardswish(a);
  return a;
}

// mish(x) = x*tanh(softplus(x)). Fully smooth (no piecewise branches), so
// unlike the two above its curvature is real everywhere.
Series mish(const Series& a0) {
  if (cpu_fp8(a0)) return mish(a0.to(ScalarType::Float32));
  PLUSS_CHECK(!dtype_of(a0.scalar_type()).is_complex(),
              "mish: complex input is not supported");
  const Series a = dtype_of(a0.scalar_type()).is_floating()
                       ? a0
                       : a0.to(promote_types(a0.scalar_type(), ScalarType::Float32));
  Series out = pluss::series::undefined();
  {
    series_tape::DisableGrad no_grad;
    out = mul(a, tanh(softplus(a, 1.0, 20.0)));
  }
  // d/dx[x*tanh(sp(x))] = tanh(sp(x)) + x*sigmoid(x)*(1-tanh(sp(x))^2);
  // sp, tanh(sp), sigmoid(x) all recomputed fresh from `a` (tracked ops, not
  // the DisableGrad-detached forward values above) for higher-order use.
  maybe_link_unary_op_(out, a, "mish", [a](const Series& g) {
    const Series t = tanh(softplus(a, 1.0, 20.0));
    const Series s = sigmoid(a);
    const Series one = scalar_like_(a, 1.0);
    return mul(g, add(t, mul(mul(a, s), sub(one, mul(t, t)))));
  });
  return out;
}
Series& mish_(Series& a) {
  a = mish(a);
  return a;
}

// threshold(x) = x if x > threshold_val else value. `value` is a raw
// constant (no gradient contribution -- the earlier where()-based composite
// already got this right since `value` was never a tracked Series, but this
// gives it its own named tape node and typed member instead of the generic
// binary `where` path).
Series threshold(const Series& a, double threshold_val, double value) {
  if (cpu_fp8(a)) return threshold(a.to(ScalarType::Float32), threshold_val, value);
  PLUSS_CHECK(a.scalar_type() != ScalarType::Bool,
              "threshold: bool input is not supported");
  PLUSS_CHECK(!dtype_of(a.scalar_type()).is_complex(),
              "threshold: complex input is not supported");
  Series out = pluss::series::undefined();
  {
    series_tape::DisableGrad no_grad;
    // Preserve fractional thresholds when comparing integral lanes. Casting
    // the threshold to the receiver dtype changes the branch around zero.
    const Series compare = dtype_of(a.scalar_type()).is_floating()
                               ? a
                               : a.to(ScalarType::Float64);
    const Series thr = scalar_like_(compare, threshold_val);
    const Series val = scalar_like_(a, value);
    out = where(le(compare, thr), val, a);  // NaN is not <= threshold: it passes through
  }
  maybe_link_unary_op_(out, a, "threshold", [a, threshold_val](const Series& g) {
    const Series compare = dtype_of(a.scalar_type()).is_floating()
                               ? a
                               : a.to(ScalarType::Float64);
    const Series thr = scalar_like_(compare, threshold_val);
    const Series zero = scalar_like_(a, 0.0);
    const Series one = scalar_like_(a, 1.0);
    return mul(g, where(gt(compare, thr), one, zero));
  });
  return out;
}
Series& threshold_(Series& a, double threshold_val, double value) {
  a = threshold(a, threshold_val, value);
  return a;
}

static bool softmax_rows_native_(const Series& a, std::int64_t d, bool allow_narrow=false) {
  if (allow_narrow && a.platform()==Platform::CPU &&
      (a.scalar_type()==ScalarType::Float16 || a.scalar_type()==ScalarType::BFloat16))
    return a.dim()>=1 && d==a.dim()-1 && a.size(d)>=2;
  return a.platform() == Platform::CPU && (a.scalar_type() == ScalarType::Float32 || a.scalar_type() == ScalarType::Float64) &&
         a.dim() >= 1 && d == a.dim() - 1 && a.size(d) >= 2;
}
// The shift that keeps exp() in range: the maximum along `d`. An empty lane has no maximum; its sum (zero) is the shift.
static Series lane_shift_(const Series& a, std::int64_t d) {
  return d >= 0 && d < a.dim() && a.size(d) == 0 ? sum(a, d, true) : amax(a, d, true);
}
static bool promoted_logits_(const Series& a) {
  return a.platform()==Platform::CPU &&
         (a.scalar_type()==ScalarType::Bool || dtype_of(a.scalar_type()).is_integral() ||
          a.scalar_type()==ScalarType::Float8E4M3FN || a.scalar_type()==ScalarType::Float8E5M2);
}

// For narrow inputs every integer is exactly representable in FP32.
// For wider inputs shift in the original integer domain before further math.
static Series float_logits_(const Series& a,std::int64_t d,Series* restore=nullptr) {
  if (a.dtype().itemsize<4 || a.numel()==0) return a.to(ScalarType::Float32);
  const auto input=a.contiguous();
  const auto maxima=amax(input,d,true).contiguous();
  if (restore) *restore=maxima.to(ScalarType::Float32);
  return native::cpu::shifted_integer_logits(input,maxima,d);
}

Series softmax(const Series& a, std::int64_t dim) {
  if (a.platform()==Platform::CPU && a.dtype().is_complex()) return softmax(abs(a),dim);
  const auto nd = a.dim();
  const std::int64_t d = dim < 0 ? dim + nd : dim;
  if (d>=0 && d<nd && promoted_logits_(a)) return softmax(float_logits_(a,d),d);
  Series out = pluss::series::undefined();
  {
    // The max-subtract/exp/sum/div chain is purely for a numerically stable
    // forward value; none of those intermediates feed the analytic reverse
    // rule below, so building their tape nodes would be pure waste.
    series_tape::DisableGrad no_grad;
    if (softmax_rows_native_(a, d, true)) {
      out = native::cpu::softmax(a, d);  // one fused pass per row
    } else {
    const Series aa = a.contiguous();
    const Series m = lane_shift_(aa, d);
    const Series z = sub(aa, m);
    const Series e = exp(z);
    const Series s = sum(e, d, true);
    out = div(e, s);
    }
  }
  // Standard softmax-Jacobian VJP: dL/dx = p * (dL/dp - sum(dL/dp * p, dim)).
  maybe_link_unary_op_(out, a, "softmax", [a, d](const Series& g) {
    const Series p = softmax(a, d);  // fresh, tracked -- keeps dp/dx in the graph for higher order
    const Series dot = sum(mul(g, p), d, true);
    return mul(p, sub(g, dot));
  });
  return out;
}
Series log_softmax(const Series& a, std::int64_t dim) {
  if (a.platform()==Platform::CPU && a.dtype().is_complex()) return log_softmax(abs(a),dim);
  const auto nd = a.dim();
  const std::int64_t d = dim < 0 ? dim + nd : dim;
  if (d>=0 && d<nd && promoted_logits_(a)) return log_softmax(float_logits_(a,d),d);
  Series out = pluss::series::undefined();
  {
    series_tape::DisableGrad no_grad;  // see softmax() -- forward intermediates are throwaway
    if (softmax_rows_native_(a, d, true)) {
      out = native::cpu::log_softmax(a, d);
    } else {
    const Series aa = a.contiguous();
    const Series m = lane_shift_(aa, d);
    const Series z = sub(aa, m);
    const Series lse = log(sum(exp(z), d, true));
    out = sub(z, lse);
    }
  }
  // dL/dx = dL/dlogp - softmax(x) * sum(dL/dlogp, dim).
  maybe_link_unary_op_(out, a, "log_softmax", [a, d](const Series& g) {
    const Series p = softmax(a, d);  // fresh, tracked
    const Series sum_g = sum(g, d, true);
    return sub(g, mul(p, sum_g));
  });
  return out;
}
Series logsumexp(const Series& a, std::int64_t dim, bool keepdim) {
  const auto nd = a.dim();
  const std::int64_t d = dim < 0 ? dim + nd : dim;
  if (d>=0 && d<nd && promoted_logits_(a)) {
    auto restore=pluss::series::undefined();
    auto result=logsumexp(float_logits_(a,d,&restore),d,true);
    if (restore.defined()) result=add(result,restore);
    return keepdim ? result : result.squeeze(d);
  }
  Series out = pluss::series::undefined();
  {
    series_tape::DisableGrad no_grad;  // see softmax() -- forward intermediates are throwaway
    if (softmax_rows_native_(a, d)) {
      out = native::cpu::logsumexp(a, d, keepdim);
    } else {
    const Series aa = a.contiguous();
    const Series m0 = lane_shift_(aa, d);
    const Series m = where(isinf(m0), scalar_like_(m0, 0.0), m0);  // an infinite maximum must not shift the terms to inf - inf
    out = add(log(sum(exp(sub(aa, m)), d, true)), m);
    if (!keepdim) out = out.squeeze(d);
    }
  }
  // d(logsumexp)/dx = softmax(x, dim); reinsert the reduced axis on the
  // incoming cotangent when the forward squeezed it away.
  maybe_link_unary_op_(out, a, "logsumexp", [a, d, keepdim](const Series& g) {
    const Series p = softmax(a, d);  // fresh, tracked; reuses the fused softmax above
    const Series g_bc = keepdim ? g : g.unsqueeze(d);
    return mul(p, g_bc);
  });
  return out;
}

// scatter with places written more than once, on the device: the last write wins, as on the CPU. Each place takes the
// latest source position aimed at it, and the value found there.
static Series mps_last_write_(const Series& out, std::int64_t dim, const Series& index, const Series& src) {
  series_tape::DisableGrad no_grad;
  const std::vector<std::int64_t> shape(out.sizes().begin(), out.sizes().end());
  const Series position = pluss::codem::factory::arange(0.0, static_cast<double>(src.numel()), 1.0, ScalarType::Int32)
                              .to(out.platform()).reshape(std::vector<std::int64_t>(src.sizes().begin(), src.sizes().end()));
  const Series none = pluss::codem::factory::full(out.sizes(), -1.0, ScalarType::Int32).to(out.platform());
  const Series winner = ops_internal::scatter_reduce(none, dim, index, position, "amax", true);
  const Series written = ops_internal::ge(winner, scalar_like_(winner, 0.0));
  const Series from = ops_internal::where(written, winner, scalar_like_(winner, 0.0)).to(ScalarType::Int64).flatten(0, -1);
  const Series picked = src.contiguous().flatten(0, -1).gather(0, from).reshape(shape);
  return ops_internal::where(written, picked, out).contiguous();
}

static bool mps_scatter_has_duplicate_targets_(
    const Series& out_contig,
    std::int64_t dim,
    const Series& index_i64_contig) {
  // Count the writes each place receives, on the device: two or more is a duplicate.
  series_tape::DisableGrad no_grad;
  if (index_i64_contig.numel() < 2) return false;
  const Series ones = pluss::codem::factory::ones(index_i64_contig.sizes(), ScalarType::Float32).to(out_contig.platform());
  const Series writes = ops_internal::scatter_add(
      pluss::codem::factory::zeros(out_contig.sizes(), ScalarType::Float32).to(out_contig.platform()), dim, index_i64_contig, ones);
  const ::pluss::detail::ResultRead checking;  // one number
  return ops_internal::amax(writes).item<float>() > 1.5f;
}

Series scatter(const Series& a, std::int64_t dim, const Series& index, const Series& src) {
  require_same_platform(a, index, "scatter");
  require_same_platform(a, src, "scatter");
  Series out = pluss::series::undefined();
  Series idx = (index.scalar_type() == ScalarType::Int64 ? index : index.to(ScalarType::Int64)).contiguous();
  if (a.platform() == Platform::MPS) {
    const ScalarType out_dt = a.scalar_type();
    const bool supports_direct =
        native::mps::supports_scatter(out_dt, idx.scalar_type(), out_dt) &&
        (src.scalar_type() == out_dt || native::mps::supports_cast(src.scalar_type(), out_dt));
    const bool supports_f32 =
        native::mps::supports_scatter(ScalarType::Float32, idx.scalar_type(), ScalarType::Float32);
    const bool supports_f32_lane =
        supports_f32 &&
        mps_exact_f32_roundtrip_lane_dtype_(out_dt) &&
        (src.scalar_type() == ScalarType::Float32 ||
         mps_exact_f32_roundtrip_lane_dtype_(src.scalar_type()) ||
         native::mps::supports_cast(src.scalar_type(), ScalarType::Float32));
    if ((idx.scalar_type() != ScalarType::Int64 || (!supports_direct && !supports_f32_lane))) {
      require_mps_native_dispatch_supported_("scatter");
    }
    if (supports_direct) {
      out = a.contiguous().clone();
      const Series ss = src.expand(idx.sizes(), true).to(out_dt).contiguous();
      if (mps_scatter_has_duplicate_targets_(out, dim, idx)) {
        out = mps_last_write_(out, dim, idx, ss);
      } else {
        native::mps::scatter_set_(out, dim, idx, ss);
      }
    } else {
      require_mps_support_or_policy_(supports_f32_lane, "scatter");
      if (supports_f32_lane) {
        Series out_f = a.to(ScalarType::Float32).contiguous().clone();
        Series src_f = src.expand(idx.sizes(), true).to(ScalarType::Float32).contiguous();
        if (mps_scatter_has_duplicate_targets_(out_f, dim, idx)) {
          out = mps_last_write_(out_f, dim, idx, src_f).to(a.scalar_type());
        } else {
          native::mps::scatter_set_(out_f, dim, idx, src_f);
          out = (a.scalar_type() == ScalarType::Float32) ? out_f : out_f.to(a.scalar_type());
        }
      }
    }
  } else if (a.platform() == Platform::CUDA) {
    const bool native_enabled = native::cuda::native_scatter_gather_enabled();
    const bool native_strict = native::cuda::native_scatter_gather_strict();
    const bool route_supported = native::cuda::supports_scatter(a, dim, index, src);
    out = cuda_device_or_bridge_(
        "scatter",
        [&]() -> Series {
          return device_scatter_(a, dim, index, src, a.scalar_type(), /*add=*/false);
        },
        [&]() { return native::cpu::scatter(a, dim, index, src); });
  } else {
    require_backend_dispatch_supported_(a.platform(), "scatter");
    out = native::cpu::scatter(a, dim, index, src);
  }

  if (series_tape::recording_enabled()) {
    const bool ta = series_tape::tracks_slope(a);
    const bool ts = series_tape::tracks_slope(src);
    if (ta || ts) {
      auto link = std::make_shared<series_tape::SourceLink>();
      link->op_name = "scatter";
      link->parents = {a, src};
      // With a fixed integer index, scatter is linear in both value inputs.
      // Its reverse is expressed entirely through tracked scatter/gather ops.
      link->higher_order_support = series_tape::HigherOrderSupport::Traceable;
      link->propagate = [a, src, idx, dim, ta, ts](const Series& out_sens) {
        if (ta) {
          Series zeros = pluss::codem::factory::zeros(idx.sizes(), out_sens.scalar_type()).to(out_sens.platform());
          Series ga = scatter(out_sens, dim, idx, zeros);
          if (ga.scalar_type() != a.scalar_type()) ga = ga.to(a.scalar_type());
          if (ga.platform() != a.platform()) ga = ga.to(a.platform());
          series_tape::accumulate_sensitivity(a, ga);
        }
        if (ts) {
          Series gs = gather(out_sens, dim, idx);
          gs = reduce_broadcasted_sensitivity_to_like_(gs, src, "scatter");
          if (gs.scalar_type() != src.scalar_type()) gs = gs.to(src.scalar_type());
          if (gs.platform() != src.platform()) gs = gs.to(src.platform());
          series_tape::accumulate_sensitivity(src, gs);
        }
      };
      series_tape::bind_source_link(out, std::move(link));
    }
  }
  return out;
}
Series& scatter_(Series& a, std::int64_t dim, const Series& index, const Series& src) {
  require_same_platform(a, index, "scatter_");
  require_same_platform(a, src, "scatter_");
  if (a.platform() == Platform::MPS) {
    a = scatter(a, dim, index, src);
    return a;
  }
  if (a.platform() == Platform::CUDA) {
    a.copy_(scatter(a.detach(), dim, index, src));
    return a;
  }
  require_backend_dispatch_supported_(a.platform(), "scatter_");
  native::cpu::scatter_(a, dim, index, src);
  return a;
}

static native::mps::ScatterReduceOp mps_scatter_reduce_op_(const std::string& reduce) {
  if (reduce == "prod") return native::mps::ScatterReduceOp::Prod;
  if (reduce == "sum") return native::mps::ScatterReduceOp::Sum;
  if (reduce == "amax") return native::mps::ScatterReduceOp::AMax;
  if (reduce == "amin") return native::mps::ScatterReduceOp::AMin;
  PLUSS_FAIL("scatter_reduce: unsupported reduce (expected sum|amax|amin)");
}

static double scatter_reduce_identity_(const std::string& reduce) {
  if (reduce == "sum") return 0.0;
  if (reduce == "mean") return 0.0;
  if (reduce == "prod") return 1.0;
  if (reduce == "amax") return -std::numeric_limits<double>::infinity();
  if (reduce == "amin") return +std::numeric_limits<double>::infinity();
  PLUSS_FAIL("scatter_reduce: unsupported reduce (expected sum|mean|prod|amax|amin)");
}

static double scatter_reduce_identity_for_dtype_(const std::string& reduce, ScalarType dt) {
  if (reduce == "sum" || reduce == "mean") {
    return 0.0;
  }
  if (reduce == "prod") return 1.0;
  if (dt == ScalarType::Int32) {
    if (reduce == "amax") return static_cast<double>(std::numeric_limits<std::int32_t>::lowest());
    if (reduce == "amin") return static_cast<double>(std::numeric_limits<std::int32_t>::max());
  }
  if (dt == ScalarType::Int64) {
    if (reduce == "amax") return static_cast<double>(std::numeric_limits<std::int64_t>::lowest());
    if (reduce == "amin") return static_cast<double>(std::numeric_limits<std::int64_t>::max());
  }
  return scatter_reduce_identity_(reduce);
}

static void maybe_link_scatter_reduce_(
    const Series& out,
    const Series& a,
    std::int64_t dim,
    const Series& index,
    const Series& src,
    const std::string& reduce,
    bool include_self) {
  if (!series_tape::recording_enabled()) return;
  const bool ta = series_tape::tracks_slope(a);
  const bool ts = series_tape::tracks_slope(src);
  if (!ta && !ts) return;

  // Keep parity fail-loud until remaining scatter_reduce backward rules are implemented.
  if (reduce != "sum" && reduce != "mean" && reduce != "prod" && reduce != "amax" && reduce != "amin") {
    PLUSS_FAIL(
        std::string("scatter_reduce: autodiff currently supports reduce in {'sum','mean','prod','amax','amin'} only; got reduce='") +
        reduce + "'");
  }

  const Series idx = (index.scalar_type() == ScalarType::Int64 ? index : index.to(ScalarType::Int64)).contiguous();
  auto link = std::make_shared<series_tape::SourceLink>();
  link->op_name = std::string("scatter_reduce(") + reduce + ")";
  link->parents = {a, src};
  if (reduce == "sum") {
    link->propagate = [a, src, idx, dim, include_self, ta, ts](const Series& out_sens) {
      if (ta) {
        Series ga = include_self
            ? out_sens
            : scatter(out_sens, dim, idx, pluss::codem::factory::zeros(idx.sizes(), out_sens.scalar_type()).to(out_sens.platform()));
        if (ga.scalar_type() != a.scalar_type()) ga = ga.to(a.scalar_type());
        if (ga.platform() != a.platform()) ga = ga.to(a.platform());
        series_tape::accumulate_sensitivity(a, ga);
      }
      if (ts) {
        Series gs = gather(out_sens, dim, idx);
        gs = reduce_broadcasted_sensitivity_to_like_(gs, src, "scatter_reduce");
        if (gs.scalar_type() != src.scalar_type()) gs = gs.to(src.scalar_type());
        if (gs.platform() != src.platform()) gs = gs.to(src.platform());
        series_tape::accumulate_sensitivity(src, gs);
      }
    };
  } else if (reduce == "mean") {
    link->propagate = [a, src, idx, dim, include_self, ta, ts](const Series& out_sens) {
      Series n = include_self
          ? pluss::codem::factory::ones(a.sizes(), out_sens.scalar_type()).to(out_sens.platform())
          : pluss::codem::factory::zeros(a.sizes(), out_sens.scalar_type()).to(out_sens.platform());
      const Series ones_src = pluss::codem::factory::ones(idx.sizes(), out_sens.scalar_type()).to(out_sens.platform());
      n = scatter_add(n, dim, idx, ones_src);
      const Series safe_n = n.clamp_min(1.0);
      const Series grad_distributed = out_sens.div(safe_n);

      if (ta) {
        Series ga = include_self
            ? grad_distributed
            : scatter(grad_distributed, dim, idx, pluss::codem::factory::zeros(idx.sizes(), grad_distributed.scalar_type()).to(grad_distributed.platform()));
        if (ga.scalar_type() != a.scalar_type()) ga = ga.to(a.scalar_type());
        if (ga.platform() != a.platform()) ga = ga.to(a.platform());
        series_tape::accumulate_sensitivity(a, ga);
      }
      if (ts) {
        Series gs = gather(grad_distributed, dim, idx);
        gs = reduce_broadcasted_sensitivity_to_like_(gs, src, "scatter_reduce");
        if (gs.scalar_type() != src.scalar_type()) gs = gs.to(src.scalar_type());
        if (gs.platform() != src.platform()) gs = gs.to(src.platform());
        series_tape::accumulate_sensitivity(src, gs);
      }
    };
  } else if (reduce == "prod") {
    link->propagate = [a, saved = series_tape::SavedOutput(out), src, idx, dim, include_self, ta, ts](const Series& out_sens) {
      const Series out = saved;
      const Series zero = pluss::codem::factory::zeros({}, out_sens.scalar_type()).to(out_sens.platform());
      const Series one = pluss::codem::factory::ones({}, out_sens.scalar_type()).to(out_sens.platform());
      const Series a_value = a.to(out_sens.scalar_type());
      const Series src_value = src.expand(idx.sizes(), true).to(out_sens.scalar_type());
      const Series a_is_zero = a_value.eq(zero);
      const Series src_is_zero = src_value.eq(zero);

      // The scatter_reduce backward rule. Receiver and source
      // use different exclusive products because source zero counts
      // intentionally exclude zeros from the receiver.
      const Series masked_a = where(a_is_zero, one, a_value);
      const Series masked_a_result = scatter_reduce(
          masked_a, dim, idx, src_value, "prod", include_self);
      Series ga = out_sens.mul(masked_a_result).div(masked_a);

      const Series src_zero_count = scatter_add(
          pluss::codem::factory::zeros(a.sizes(), out_sens.scalar_type()).to(out_sens.platform()),
          dim,
          idx,
          src_is_zero.to(out_sens.scalar_type())).gather(dim, idx);
      const Series src_single_zero = logical_and(src_is_zero, src_zero_count.eq(one));
      const Series masked_src = where(src_single_zero, one, src_value);
      const Series masked_src_result = scatter_reduce(
          a_value, dim, idx, masked_src, "prod", include_self);
      const Series gathered_masked_result = gather(out_sens.mul(masked_src_result), dim, idx);
      const Series gathered_result = gather(out_sens.mul(out.to(out_sens.scalar_type())), dim, idx);
      Series gs_expanded = where(
          src_single_zero,
          gathered_masked_result,
          gathered_result.div(where(src_is_zero, one, src_value)));

      if (series_tape::recording_enabled() && src_zero_count.gt(one).any().item<bool>()) {
        PLUSS_FAIL(
            "scatter_reduce: double backward is unsupported for src when more than one zero "
            "is scattered to the same receiver position");
      }

      if (!include_self) {
        ga = scatter(
            ga,
            dim,
            idx,
            pluss::codem::factory::zeros(idx.sizes(), ga.scalar_type()).to(ga.platform()));
      }

      if (ta) {
        if (ga.scalar_type() != a.scalar_type()) ga = ga.to(a.scalar_type());
        if (ga.platform() != a.platform()) ga = ga.to(a.platform());
        series_tape::accumulate_sensitivity(a, ga);
      }
      if (ts) {
        Series gs = reduce_broadcasted_sensitivity_to_like_(gs_expanded, src, "scatter_reduce");
        if (gs.scalar_type() != src.scalar_type()) gs = gs.to(src.scalar_type());
        if (gs.platform() != src.platform()) gs = gs.to(src.platform());
        series_tape::accumulate_sensitivity(src, gs);
      }
    };
  } else {
    link->propagate = [a, saved = series_tape::SavedOutput(out), src, idx, dim, include_self, ta, ts](const Series& out_sens) {
      const Series out = saved;
      // Receiver/result ties remain in PyTorch's divisor when
      // include_self=false; receiver gradients are zeroed afterwards.
      const Series self_matches = a.eq(out).to(out_sens.scalar_type());
      const Series n_mask = self_matches.scatter_add(
          dim, idx,
          src.expand(idx.sizes(), true).eq(out.gather(dim, idx)).to(out_sens.scalar_type()));
      const Series safe_n = n_mask.clamp_min(1.0);
      const Series grad_distributed = out_sens.div(safe_n);

      if (ta) {
        Series ga = a.eq(out).to(out_sens.scalar_type()).mul(grad_distributed);
        if (!include_self) {
          ga = scatter(ga, dim, idx, pluss::codem::factory::zeros(idx.sizes(), ga.scalar_type()).to(ga.platform()));
        }
        if (ga.scalar_type() != a.scalar_type()) ga = ga.to(a.scalar_type());
        if (ga.platform() != a.platform()) ga = ga.to(a.platform());
        series_tape::accumulate_sensitivity(a, ga);
      }
      if (ts) {
        const Series value = out.gather(dim, idx);
        const Series src_expanded = src.expand(idx.sizes(), true);
        Series gs_expanded =
            src_expanded.eq(value).to(out_sens.scalar_type()).mul(grad_distributed.gather(dim, idx));
        Series gs = reduce_broadcasted_sensitivity_to_like_(gs_expanded, src, "scatter_reduce");
        if (gs.scalar_type() != src.scalar_type()) gs = gs.to(src.scalar_type());
        if (gs.platform() != src.platform()) gs = gs.to(src.platform());
        series_tape::accumulate_sensitivity(src, gs);
      }
    };
  }
  series_tape::bind_source_link(out, std::move(link));
}

Series scatter_add(const Series& a, std::int64_t dim, const Series& index, const Series& src) {
  require_same_platform(a, index, "scatter_add");
  require_same_platform(a, src, "scatter_add");
  const auto out_dt = promote_types(a.scalar_type(), src.scalar_type());
  Series out = pluss::series::undefined();
  if (a.platform() == Platform::MPS) {
    const Series idx = (index.scalar_type() == ScalarType::Int64 ? index : index.to(ScalarType::Int64)).contiguous();
    const bool supports_direct = native::mps::supports_scatter_reduce(
        out_dt, idx.scalar_type(), out_dt);
    const bool supports_f32 = native::mps::supports_scatter_reduce(
        ScalarType::Float32, idx.scalar_type(), ScalarType::Float32);
    const bool supports_f32_lane =
        supports_f32 &&
        mps_exact_f32_roundtrip_lane_dtype_(out_dt);
    if ((idx.scalar_type() != ScalarType::Int64 || (!supports_direct && !supports_f32_lane))) {
      require_mps_native_dispatch_supported_("scatter_add");
    }
    require_mps_support_or_policy_(supports_direct || supports_f32_lane, "scatter_add");
    if (supports_direct) {
      Series out_native = a.to(out_dt).contiguous().clone();
      const Series ss_native = src.expand(idx.sizes(), true).to(out_dt).contiguous();
      native::mps::scatter_reduce_(out_native, dim, idx, ss_native, native::mps::ScatterReduceOp::Sum);
      out = out_native;
    } else if (supports_f32_lane) {
      Series out_f = a.to(ScalarType::Float32).contiguous().clone();
      const Series ss_f = src.expand(idx.sizes(), true).to(ScalarType::Float32).contiguous();
      native::mps::scatter_reduce_(out_f, dim, idx, ss_f, native::mps::ScatterReduceOp::Sum);
      out = (out_dt == ScalarType::Float32) ? out_f : out_f.to(out_dt);
    } else {
      require_mps_native_dispatch_supported_("scatter_add");
    }
  } else if (a.platform() == Platform::CUDA) {
    const bool native_enabled = native::cuda::native_scatter_gather_enabled();
    const bool native_strict = native::cuda::native_scatter_gather_strict();
    const bool route_supported = native::cuda::supports_scatter_add(a, dim, index, src);
    out = cuda_device_or_bridge_(
        "scatter_add",
        [&]() -> Series {
          return device_scatter_(a, dim, index, src, out_dt, /*add=*/true);
        },
        [&]() { return native::cpu::scatter_add(a, dim, index, src); });
  } else {
    require_backend_dispatch_supported_(a.platform(), "scatter_add");
    out = native::cpu::scatter_add(a.clone(), dim, index, src);
  }

  if (series_tape::recording_enabled()) {
    const bool ta = series_tape::tracks_slope(a);
    const bool ts = series_tape::tracks_slope(src);
    if (ta || ts) {
      auto idx = (index.scalar_type() == ScalarType::Int64 ? index : index.to(ScalarType::Int64)).contiguous();
      auto link = std::make_shared<series_tape::SourceLink>();
      link->op_name = "scatter_add";
      link->parents = {a, src};
      link->higher_order_support = series_tape::HigherOrderSupport::Traceable;
      link->propagate = [a, src, idx, dim](const Series& out_sens) {
        if (series_tape::tracks_slope(a)) {
          Series ga = out_sens;
          if (ga.scalar_type() != a.scalar_type()) ga = ga.to(a.scalar_type());
          if (ga.platform() != a.platform()) ga = ga.to(a.platform());
          series_tape::accumulate_sensitivity(a, ga);
        }
        if (series_tape::tracks_slope(src)) {
          Series gs = gather(out_sens, dim, idx);
          gs = reduce_broadcasted_sensitivity_to_like_(gs, src, "scatter_add");
          if (gs.scalar_type() != src.scalar_type()) gs = gs.to(src.scalar_type());
          if (gs.platform() != src.platform()) gs = gs.to(src.platform());
          series_tape::accumulate_sensitivity(src, gs);
        }
      };
      series_tape::bind_source_link(out, std::move(link));
    }
  }
  return out;
}
Series& scatter_add_(Series& a, std::int64_t dim, const Series& index, const Series& src) {
  require_same_platform(a, index, "scatter_add_");
  require_same_platform(a, src, "scatter_add_");
  if (a.platform() == Platform::MPS) {
    a = scatter_add(a, dim, index, src).to(a.scalar_type());
    return a;
  }
  if (a.platform() == Platform::CUDA) {
    a.copy_(scatter_add(a.detach(), dim, index, src).to(a.scalar_type()));
    return a;
  }
  require_backend_dispatch_supported_(a.platform(), "scatter_add_");
  // A source that broadcasts to the index shape (a size-1 dimension) is expanded first; a larger source is read as is.
  bool broadcasts = src.dim() == index.dim() && src.sizes() != index.sizes();
  for (std::int64_t d = 0; broadcasts && d < src.dim(); ++d) {
    broadcasts = src.size(d) == index.size(d) || src.size(d) == 1;
  }
  if (broadcasts) {
    native::cpu::scatter_add_inplace(a, dim, index, src.expand(index.sizes(), true).contiguous());
    return a;
  }
  native::cpu::scatter_add_inplace(a, dim, index, src);
  return a;
}
// MPS mean: the sum and the number of contributions, both from the device add kernels; integers round toward minus
// infinity, and a slot nothing reached keeps its own value, as on the CPU.
static Series mps_scatter_mean_(const Series& a, std::int64_t dim, const Series& index, const Series& src, ScalarType out_dt,
                                bool include_self) {
  series_tape::DisableGrad no_grad;
  const Series idx = (index.scalar_type() == ScalarType::Int64 ? index : index.to(ScalarType::Int64)).contiguous();
  const Series own = a.to(out_dt).contiguous();
  const Series zeros = pluss::codem::factory::zeros(a.sizes(), out_dt).to(a.platform());
  const Series total = scatter_add(include_self ? own : zeros, dim, idx, src.expand(idx.sizes(), true).to(out_dt).contiguous());
  const Series reached = scatter_add(pluss::codem::factory::zeros(a.sizes(), ScalarType::Int32).to(a.platform()), dim, idx,
                                     pluss::codem::factory::ones(idx.sizes(), ScalarType::Int32).to(a.platform()));
  const Series count = reached.to(out_dt).add(include_self ? 1.0 : 0.0);
  const Series divisor = maximum(count, scalar_like_(count, 1.0));
  const Series mean = dtype_of(out_dt).is_integral() ? mps_int_floor_divide(total, divisor) : div(total, divisor);
  return where(gt(reached, scalar_like_(reached, 0.0)), mean, own);
}
Series scatter_reduce(const Series& a, std::int64_t dim, const Series& index, const Series& src, const std::string& reduce, bool include_self) {
  require_same_platform(a, index, "scatter_reduce");
  require_same_platform(a, src, "scatter_reduce");
  const auto out_dt = promote_types(a.scalar_type(), src.scalar_type());
  Series out = pluss::series::undefined();
  if (a.platform() == Platform::MPS) {
    if (reduce == "mean") {
      out = mps_scatter_mean_(a, dim, index, src, out_dt, include_self);
      maybe_link_scatter_reduce_(out, a, dim, index, src, reduce, include_self);
      return out;
    }
    const Series idx = (index.scalar_type() == ScalarType::Int64 ? index : index.to(ScalarType::Int64)).contiguous();
    const auto rop = mps_scatter_reduce_op_(reduce);
    const bool supports_direct = native::mps::supports_scatter_reduce(out_dt, idx.scalar_type(), out_dt);
    const bool supports_f32 = native::mps::supports_scatter_reduce(
        ScalarType::Float32, idx.scalar_type(), ScalarType::Float32);
    const bool supports_f32_lane =
        supports_f32 &&
        mps_exact_f32_roundtrip_lane_dtype_(out_dt);
    if ((idx.scalar_type() != ScalarType::Int64 || (!supports_direct && !supports_f32_lane))) {
      require_mps_native_dispatch_supported_("scatter_reduce");
    }
    if (supports_direct) {
      out = include_self
                     ? a.to(out_dt).clone().contiguous()
                     : pluss::codem::factory::full(a.sizes(), scatter_reduce_identity_for_dtype_(reduce, out_dt), out_dt)
                           .to(a.platform())
                           .contiguous();
      const Series ss = src.expand(idx.sizes(), true).to(out_dt).contiguous();
      native::mps::scatter_reduce_(out, dim, idx, ss, rop);
    } else {
      require_mps_support_or_policy_(supports_f32_lane, "scatter_reduce");
      if (supports_f32_lane) {
        Series out_f = include_self
                         ? a.to(ScalarType::Float32).clone().contiguous()
                         : pluss::codem::factory::full(a.sizes(), scatter_reduce_identity_(reduce), ScalarType::Float32)
                               .to(a.platform())
                               .contiguous();
        const Series ss_f = src.expand(idx.sizes(), true).to(ScalarType::Float32).contiguous();
        native::mps::scatter_reduce_(out_f, dim, idx, ss_f, rop);
        out = out_f.to(out_dt);
      }
    }
    if (!include_self && idx.numel() > 0 && out.defined()) {
      // The reduction started from an identity value; a slot that no source element reached keeps its own value.
      series_tape::DisableGrad no_grad;
      const Series reached = scatter_add(pluss::codem::factory::zeros(a.sizes(), ScalarType::Float32).to(a.platform()), dim, idx,
                                         pluss::codem::factory::ones(idx.sizes(), ScalarType::Float32).to(a.platform()));
      out = where(gt(reached, scalar_like_(reached, 0.5)), out, a.to(out_dt));
    }
  } else if (a.platform() == Platform::CUDA) {
    out = cuda_scatter_reduce_(a, dim, index, src, reduce, include_self, false, 0.0);
  } else {
    require_backend_dispatch_supported_(a.platform(), "scatter_reduce");
    out = native::cpu::scatter_reduce(a, dim, index, src, reduce, include_self);
  }
  maybe_link_scatter_reduce_(out, a, dim, index, src, reduce, include_self);
  return out;
}
Series scatter_reduce(const Series& a, std::int64_t dim, const Series& index, const Series& src, const std::string& reduce, bool include_self, bool has_initial, double initial) {
  require_same_platform(a, index, "scatter_reduce");
  require_same_platform(a, src, "scatter_reduce");
  const auto out_dt = promote_types(a.scalar_type(), src.scalar_type());
  Series out = pluss::series::undefined();
  if (a.platform() == Platform::MPS) {
    if (reduce == "mean") {
      // The mean with an initial value has no Metal kernel.
      require_mps_native_dispatch_supported_("scatter_reduce (mean with an initial value)");
    }
    const Series idx = (index.scalar_type() == ScalarType::Int64 ? index : index.to(ScalarType::Int64)).contiguous();
    const auto rop = mps_scatter_reduce_op_(reduce);
    const bool supports_direct = native::mps::supports_scatter_reduce(out_dt, idx.scalar_type(), out_dt);
    const bool supports_f32 = native::mps::supports_scatter_reduce(
        ScalarType::Float32, idx.scalar_type(), ScalarType::Float32);
    const bool supports_f32_lane =
        supports_f32 &&
        mps_exact_f32_roundtrip_lane_dtype_(out_dt);
    if ((idx.scalar_type() != ScalarType::Int64 || (!supports_direct && !supports_f32_lane))) {
      require_mps_native_dispatch_supported_("scatter_reduce");
    }
    if (supports_direct) {
      out = has_initial
                     ? pluss::codem::factory::full(a.sizes(), initial, out_dt).to(a.platform()).contiguous()
                     : (include_self
                          ? a.to(out_dt).clone().contiguous()
                          : pluss::codem::factory::full(a.sizes(), scatter_reduce_identity_for_dtype_(reduce, out_dt), out_dt)
                                .to(a.platform())
                                .contiguous());
      if (has_initial && include_self) {
        const Series aa = a.to(out_dt);
        if (reduce == "sum") out = add(out, aa);
        else if (reduce == "amax") out = maximum(out, aa);
        else if (reduce == "amin") out = minimum(out, aa);
        else if (reduce == "prod") out = mul(out, aa);
        else PLUSS_FAIL("scatter_reduce: unsupported reduce (expected sum|amax|amin)");
      }
      const Series ss = src.expand(idx.sizes(), true).to(out_dt).contiguous();
      native::mps::scatter_reduce_(out, dim, idx, ss, rop);
    } else {
      require_mps_support_or_policy_(supports_f32_lane, "scatter_reduce");
      if (supports_f32_lane) {
        Series out_f = has_initial
                         ? pluss::codem::factory::full(a.sizes(), initial, ScalarType::Float32).to(a.platform()).contiguous()
                         : (include_self
                              ? a.to(ScalarType::Float32).clone().contiguous()
                              : pluss::codem::factory::full(a.sizes(), scatter_reduce_identity_(reduce), ScalarType::Float32)
                                    .to(a.platform())
                                    .contiguous());
        if (has_initial && include_self) {
          const Series aa_f = a.to(ScalarType::Float32);
          if (reduce == "sum") out_f = add(out_f, aa_f);
          else if (reduce == "amax") out_f = maximum(out_f, aa_f);
          else if (reduce == "amin") out_f = minimum(out_f, aa_f);
          else if (reduce == "prod") out_f = mul(out_f, aa_f);
          else PLUSS_FAIL("scatter_reduce: unsupported reduce (expected sum|amax|amin)");
        }
        const Series ss_f = src.expand(idx.sizes(), true).to(ScalarType::Float32).contiguous();
        native::mps::scatter_reduce_(out_f, dim, idx, ss_f, rop);
        out = out_f.to(out_dt);
      }
    }
  } else if (a.platform() == Platform::CUDA) {
    out = cuda_scatter_reduce_(a, dim, index, src, reduce, include_self, true, initial);
  } else {
    require_backend_dispatch_supported_(a.platform(), "scatter_reduce");
    out = native::cpu::scatter_reduce(a, dim, index, src, reduce, include_self, has_initial, initial);
  }
  maybe_link_scatter_reduce_(out, a, dim, index, src, reduce, include_self);
  return out;
}
Series& scatter_reduce_(Series& a, std::int64_t dim, const Series& index, const Series& src, const std::string& reduce, bool include_self) {
  require_same_platform(a, index, "scatter_reduce_");
  require_same_platform(a, src, "scatter_reduce_");
  if (a.platform() == Platform::MPS) {
    a = scatter_reduce(a, dim, index, src, reduce, include_self).to(a.scalar_type());
    return a;
  }
  if (a.platform() == Platform::CUDA) {
    a.copy_(scatter_reduce(a.detach(), dim, index, src, reduce, include_self).to(a.scalar_type()));
    return a;
  }
  require_backend_dispatch_supported_(a.platform(), "scatter_reduce_");
  native::cpu::scatter_reduce_inplace(a, dim, index, src, reduce, include_self);
  return a;
}
Series& scatter_reduce_(Series& a, std::int64_t dim, const Series& index, const Series& src, const std::string& reduce, bool include_self, bool has_initial, double initial) {
  require_same_platform(a, index, "scatter_reduce_");
  require_same_platform(a, src, "scatter_reduce_");
  if (a.platform() == Platform::MPS) {
    a = scatter_reduce(a, dim, index, src, reduce, include_self, has_initial, initial).to(a.scalar_type());
    return a;
  }
  if (a.platform() == Platform::CUDA) {
    a.copy_(scatter_reduce(a.detach(), dim, index, src, reduce, include_self, true, initial).to(a.scalar_type()));
    return a;
  }
  require_backend_dispatch_supported_(a.platform(), "scatter_reduce_");
  native::cpu::scatter_reduce_inplace(a, dim, index, src, reduce, include_self, has_initial, initial);
  return a;
}

Series gather(const Series& input, std::int64_t dim, const Series& index) {
  require_same_platform(input, index, "gather");
  const auto nd = input.dim();
  if (dim < 0) dim += nd;
  PLUSS_CHECK(dim >= 0 && dim < nd, "gather: dim out of range");
  if (input.platform() == Platform::MPS) {
    const bool index_native_lane =
        index.scalar_type() == ScalarType::Int64 ||
        native::mps::supports_cast(index.scalar_type(), ScalarType::Int64);
    const bool input_native_lane =
        native::mps::supports_gather(input.scalar_type(), ScalarType::Int64) ||
        mps_exact_f32_roundtrip_lane_dtype_(input.scalar_type());
    if ((!index_native_lane || !input_native_lane)) {
      require_mps_native_dispatch_supported_("gather");
    }
  }
  auto in = input.contiguous();
  if (input.platform() == Platform::MPS && index.scalar_type() != ScalarType::Int64) {
    require_mps_support_or_policy_(
        native::mps::supports_cast(index.scalar_type(), ScalarType::Int64),
        "gather");
  }
  auto idx = (index.scalar_type() == ScalarType::Int64 ? index : index.to(ScalarType::Int64)).contiguous();
  Series out = pluss::series::undefined();
  if (input.platform() == Platform::MPS) {
    if (native::mps::supports_gather(in.scalar_type(), idx.scalar_type())) {
      out = pluss::codem::factory::empty(std::vector<std::int64_t>(idx.sizes().begin(), idx.sizes().end()),
                          in.scalar_type(),
                          in.platform());
      native::mps::gather(in, dim, idx, out);
    } else {
      const bool supports_f32 = native::mps::supports_gather(ScalarType::Float32, idx.scalar_type());
      require_mps_support_or_policy_(supports_f32, "gather");
      if (supports_f32) {
        if (in.scalar_type() != ScalarType::Float32) {
          const bool cast_supported =
              mps_exact_f32_roundtrip_lane_dtype_(in.scalar_type()) ||
              (native::mps::supports_cast(in.scalar_type(), ScalarType::Float32) &&
               native::mps::supports_cast(ScalarType::Float32, input.scalar_type()));
          require_mps_support_or_policy_(cast_supported, "gather");
        }
        Series in_f = in.to(ScalarType::Float32);
        Series out_f = pluss::codem::factory::empty(std::vector<std::int64_t>(idx.sizes().begin(), idx.sizes().end()),
                                     ScalarType::Float32,
                                     in.platform());
        native::mps::gather(in_f, dim, idx, out_f);
        out = out_f.to(input.scalar_type());
      }
    }
  } else if (input.platform() == Platform::CUDA) {
    const bool native_enabled = native::cuda::native_scatter_gather_enabled();
    const bool native_strict = native::cuda::native_scatter_gather_strict();
    const bool route_supported = native::cuda::supports_gather(input, dim, index);
    out = cuda_device_or_bridge_(
        "gather",
        [&]() -> Series {
          Series r = pluss::codem::factory::empty(index.sizes(), input.scalar_type(), Platform::CUDA);
          return native::cuda::run_gather(input, dim, index.to(ScalarType::Int64), r) ? r : pluss::series::undefined();
        },
        [&]() { return native::cpu::gather(in, dim, idx); });
  } else {
    require_backend_dispatch_supported_(input.platform(), "gather");
    out = native::cpu::gather(in, dim, idx);
  }

  maybe_link_unary_op_(
      out,
      input,
      "gather",
      [input, idx, dim](const Series& out_sens) {
        Series sens = out_sens;
        if (sens.scalar_type() != input.scalar_type()) sens = sens.to(input.scalar_type());
        if (sens.platform() != input.platform()) sens = sens.to(input.platform());
        Series base = pluss::codem::factory::zeros(input.sizes(), input.scalar_type()).to(input.platform());
        return scatter_add(base, dim, idx, sens);
      });
  return out;
}


Series maximum(const Series& a, const Series& b) {
  require_same_platform(a, b, "maximum");
  if (a.scalar_type() == ScalarType::Bool && b.scalar_type() == ScalarType::Bool)
    return logical_or(a, b);  // the larger of two Bools is their "or"
  auto out = pluss::codem::factory::empty(SeriesIterator::broadcast_shape(a.sizes(), b.sizes()), promote_types(a.scalar_type(), b.scalar_type()), a.platform());
  auto aa = a.contiguous().to(out.scalar_type());
  auto bb = b.contiguous().to(out.scalar_type());
  if (a.platform() == Platform::MPS && out.scalar_type() == ScalarType::Float32) {
    native::mps::maximum(aa, bb, out);
  } else if (a.platform() == Platform::MPS && is_int_value_dtype_(out.scalar_type())) {
    out = where(gt(aa, bb), aa, bb);
  } else if (a.platform() == Platform::CUDA) {
    const bool native_enabled = native::cuda::native_elementwise_enabled();
    const bool native_strict = native::cuda::native_elementwise_strict();
    const bool route_supported = native::cuda::supports_binary_elementwise(aa, bb);
    if (native_enabled && route_supported) {
      if (!native::cuda::run_binary_elementwise(native::cpu::BinaryOpId::Maximum, aa, bb, out)) {
        PLUSS_FAIL("maximum: native CUDA elementwise kernel launch failed");
      }
    } else {
      out = cuda_route_or_bridge_(
          "maximum",
          native_enabled,
          native_strict,
          route_supported,
          [&]() {
            native::cpu::maximum(aa, bb, out);
            return out;
          });
    }
  } else {
    require_backend_dispatch_supported_(a.platform(), "maximum");
    native::cpu::maximum(aa, bb, out);
  }
  if (binary_link_wanted_(a, b)) maybe_link_binary_rule_(
      out, a, b, "maximum", autodiff_binary::Rule::Maximum);
  return out;
}

Series minimum(const Series& a, const Series& b) {
  require_same_platform(a, b, "minimum");
  if (a.scalar_type() == ScalarType::Bool && b.scalar_type() == ScalarType::Bool)
    return logical_and(a, b);  // the smaller of two Bools is their "and"
  auto out = pluss::codem::factory::empty(SeriesIterator::broadcast_shape(a.sizes(), b.sizes()), promote_types(a.scalar_type(), b.scalar_type()), a.platform());
  auto aa = a.contiguous().to(out.scalar_type());
  auto bb = b.contiguous().to(out.scalar_type());
  if (a.platform() == Platform::MPS && out.scalar_type() == ScalarType::Float32) {
    native::mps::minimum(aa, bb, out);
  } else if (a.platform() == Platform::MPS && is_int_value_dtype_(out.scalar_type())) {
    out = where(lt(aa, bb), aa, bb);
  } else if (a.platform() == Platform::CUDA) {
    const bool native_enabled = native::cuda::native_elementwise_enabled();
    const bool native_strict = native::cuda::native_elementwise_strict();
    const bool route_supported = native::cuda::supports_binary_elementwise(aa, bb);
    if (native_enabled && route_supported) {
      if (!native::cuda::run_binary_elementwise(native::cpu::BinaryOpId::Minimum, aa, bb, out)) {
        PLUSS_FAIL("minimum: native CUDA elementwise kernel launch failed");
      }
    } else {
      out = cuda_route_or_bridge_(
          "minimum",
          native_enabled,
          native_strict,
          route_supported,
          [&]() {
            native::cpu::minimum(aa, bb, out);
            return out;
          });
    }
  } else {
    require_backend_dispatch_supported_(a.platform(), "minimum");
    native::cpu::minimum(aa, bb, out);
  }
  if (binary_link_wanted_(a, b)) maybe_link_binary_rule_(
      out, a, b, "minimum", autodiff_binary::Rule::Minimum);
  return out;
}

Series atan2(const Series& a, const Series& b) {
  require_same_platform(a, b, "atan2");
  {
    const auto integral = [](ScalarType t) { return t == ScalarType::Bool || dtype_of(t).is_integral(); };
    if (integral(a.scalar_type()) && integral(b.scalar_type())) return atan2(a.to(ScalarType::Float32), b.to(ScalarType::Float32));
  }
  if (a.platform() == Platform::MPS) {
    const Series aa = a.contiguous().to(ScalarType::Float32);
    const Series bb = b.contiguous().to(ScalarType::Float32);
    Series out = pluss::codem::factory::empty(SeriesIterator::broadcast_shape(aa.sizes(), bb.sizes()), ScalarType::Float32, Platform::MPS);
    native::mps::atan2(aa, bb, out);
    if (binary_link_wanted_(a, b)) maybe_link_binary_op_(
        out, a, b, "atan2",
        [a, b](const Series& g) { return div(mul(g, b), add(square(a), square(b))); },
        [a, b](const Series& g) { return div(mul(neg(g), a), add(square(a), square(b))); });
    return out;
  }
  auto out = pluss::codem::factory::empty(SeriesIterator::broadcast_shape(a.sizes(), b.sizes()), promote_types(a.scalar_type(), b.scalar_type()), a.platform());
  if (a.platform() == Platform::CUDA) {
    const Series aa = a.contiguous().to(out.scalar_type()).expand(out.sizes()).contiguous();
    const Series bb = b.contiguous().to(out.scalar_type()).expand(out.sizes()).contiguous();
    PLUSS_CHECK(native::cuda::run_math(native::cuda::MathOp::Atan2, aa, bb, out), "atan2: no CUDA kernel for this dtype");
  } else {
    require_backend_dispatch_supported_(a.platform(), "atan2");
    auto aa = a.contiguous().to(out.scalar_type());
    auto bb = b.contiguous().to(out.scalar_type());
    native::cpu::atan2(aa, bb, out);
  }
  // d/da atan2(a, b) = b / (a^2 + b^2);  d/db atan2(a, b) = -a / (a^2 + b^2).
  if (binary_link_wanted_(a, b)) maybe_link_binary_op_(
      out, a, b, "atan2",
      [a, b](const Series& g) { return div(mul(g, b), add(square(a), square(b))); },
      [a, b](const Series& g) { return div(mul(neg(g), a), add(square(a), square(b))); });
  return out;
}

// hypot(a, b) = sqrt(a^2 + b^2), evaluated in the scaled form
//   hi * sqrt(1 + (lo/hi)^2),  hi = max(|a|,|b|),  lo = min(|a|,|b|)
// so the intermediate square never overflows unless the true result does.
// The stable forward routes through max(), whose tie subgradient would misroute
// the gradient at |a| == |b|, so the analytic rule da = a/h, db = b/h is bound
// explicitly (0 at a == b == 0).
Series hypot(const Series& a, const Series& b) {
  if (a.scalar_type() == b.scalar_type() && (cpu_fp8(a) || cpu_unsigned(a) || (a.platform() == Platform::CPU && a.scalar_type() == ScalarType::Bool)))
    return hypot(a.to(ScalarType::Float32), b.to(ScalarType::Float32));
  require_same_platform(a, b, "hypot");
  Series out = pluss::series::undefined();
  {
    series_tape::DisableGrad ng;
    const Series aa = abs(a);
    const Series bb = abs(b);
    const Series hi = maximum(aa, bb);
    const Series lo = minimum(aa, bb);
    const Series is_zero = eq(hi, scalar_like_(hi, 0.0));
    const Series safe_hi = where(is_zero, scalar_like_(hi, 1.0), hi);
    const Series ratio = div(lo, safe_hi);
    out = mul(hi, sqrt(add(scalar_like_(hi, 1.0), mul(ratio, ratio))));
    out = where(is_zero, scalar_like_(out, 0.0), out);
  }
  if (binary_link_wanted_(a, b)) maybe_link_binary_op_(
      out, a, b, "hypot",
      [a, out = series_tape::SavedOutput(out)](const Series& g) {
        const Series safe = where(eq(out, scalar_like_(out, 0.0)), scalar_like_(out, 1.0), out);
        return where(eq(out, scalar_like_(out, 0.0)), scalar_like_(g, 0.0), div(mul(g, a), safe));
      },
      [b, out = series_tape::SavedOutput(out)](const Series& g) {
        const Series safe = where(eq(out, scalar_like_(out, 0.0)), scalar_like_(out, 1.0), out);
        return where(eq(out, scalar_like_(out, 0.0)), scalar_like_(g, 0.0), div(mul(g, b), safe));
      });
  return out;
}

// logaddexp(a, b) = log(exp(a) + exp(b)), evaluated as
//   m + log1p(exp(-|a - b|)),  m = max(a, b)
// so no intermediate exp overflows. Both operands -inf -> -inf. The analytic
// gradient da = sigmoid(a - b), db = sigmoid(b - a) is bound explicitly so the
// max() in the stable forward does not misroute it at a == b.
Series logaddexp(const Series& a, const Series& b) {
  if (a.scalar_type() == b.scalar_type() && (cpu_fp8(a) || cpu_unsigned(a) || (a.platform() == Platform::CPU && a.scalar_type() == ScalarType::Bool)))
    return logaddexp(a.to(ScalarType::Float32), b.to(ScalarType::Float32));
  require_same_platform(a, b, "logaddexp");
  if (a.platform()==Platform::CPU && (dtype_of(a.scalar_type()).is_complex() || dtype_of(b.scalar_type()).is_complex())) {
    // Shift by a real number only, so the logarithm keeps the principal branch.
    const auto shift=maximum(real(a),real(b));
    const auto origin=where(isfinite(shift),shift,scalar_like_(shift,0.));
    const auto x=sub(a,origin), y=sub(b,origin);
    return add(origin,log(add(exp(x),exp(y))));
  }
  Series out = pluss::series::undefined();
  {
    series_tape::DisableGrad ng;
    const Series m = maximum(a, b);
    out = where(isinf(m), m, add(m, log1p(exp(neg(abs(sub(a, b)))))));
  }
  if (binary_link_wanted_(a, b)) maybe_link_binary_op_(
      out, a, b, "logaddexp",
      [a, b](const Series& g) { return mul(g, sigmoid(sub(a, b))); },
      [a, b](const Series& g) { return mul(g, sigmoid(sub(b, a))); });
  return out;
}

// logaddexp2(a, b) = log2(2^a + 2^b), evaluated as
//   m + log1p(2^(-|a - b|)) / ln 2.
// Gradient: da = 1/(1 + 2^(b - a)) = sigmoid((a - b) * ln 2), db symmetric.
Series logaddexp2(const Series& a, const Series& b) {
  if (a.scalar_type() == b.scalar_type() && (cpu_fp8(a) || cpu_unsigned(a) || (a.platform() == Platform::CPU && a.scalar_type() == ScalarType::Bool)))
    return logaddexp2(a.to(ScalarType::Float32), b.to(ScalarType::Float32));
  require_same_platform(a, b, "logaddexp2");
  if (a.platform()==Platform::CPU && (dtype_of(a.scalar_type()).is_complex() || dtype_of(b.scalar_type()).is_complex())) {
    // Shift by a real number only, so the logarithm keeps the principal branch.
    const auto shift=maximum(real(a),real(b));
    const auto origin=where(isfinite(shift),shift,scalar_like_(shift,0.));
    const auto x=sub(a,origin), y=sub(b,origin);
    return add(origin,mul(log(add(exp2(x),exp2(y))),1.4426950408889634074));
  }
  constexpr double kLn2 = 0.6931471805599453;
  Series out = pluss::series::undefined();
  {
    series_tape::DisableGrad ng;
    const Series m = maximum(a, b);
    const Series ln2 = scalar_like_(m, kLn2);
    out = where(isinf(m), m, add(m, div(log1p(exp2(neg(abs(sub(a, b))))), ln2)));
  }
  if (binary_link_wanted_(a, b)) maybe_link_binary_op_(
      out, a, b, "logaddexp2",
      [a, b](const Series& g) { return mul(g, sigmoid(mul(sub(a, b), scalar_like_(a, kLn2)))); },
      [a, b](const Series& g) { return mul(g, sigmoid(mul(sub(b, a), scalar_like_(a, kLn2)))); });
  return out;
}

// xlogy(a, b) = a * log(b), but with the convention 0 * log(0) = 0 (and, more
// generally, 0 * anything = 0). NaN in b still propagates.
Series xlogy(const Series& a, const Series& b) {
  if (a.scalar_type() == b.scalar_type() && cpu_fp8(a))
    return xlogy(a.to(ScalarType::Float32), b.to(ScalarType::Float32));
  require_same_platform(a, b, "xlogy");
  const Series prod = mul(a, log(b));
  const Series zeroed = where(eq(a, scalar_like_(a, 0.0)), scalar_like_(prod, 0.0), prod);
  return where(isnan(b), b, zeroed);
}

// Truncated-division modulo `a - b*trunc(a/b)`. Differentiable in the dividend
// (d/da = 1 a.e.) and the divisor (d/db = -trunc(a/b) a.e.); `trunc` blocks
// gradient flow through the discrete step, matching the standard subgradient.
static void link_fmod_remainder_backward_(const Series& out, const Series& a,
                                          const Series& b, const char* op,
                                          bool truncated) {
  if (binary_link_wanted_(a, b)) maybe_link_binary_op_(
      out, a, b, op,
      [](const Series& g) { return g; },
      [a, b, truncated](const Series& g) {
        const Series q = truncated ? trunc(div(a, b)) : floor(div(a, b));
        return g.mul(q.neg());
      });
}

Series fmod(const Series& a, const Series& b) {
  require_same_platform(a, b, "fmod");
  if (has_zero_integer_divisor(a, b)) {
    // Integers cannot hold the IEEE result of x % 0 (NaN), so such a division is done in floating point.
    const auto fdt = a.platform() == Platform::MPS ? ScalarType::Float32 : ScalarType::Float64;
    return fmod(a.to(fdt), b.to(fdt));
  }
  if (mps_exact_int_pair(a, b)) {
    const Series q = mps_int_truncating_divide(a, b);
    return sub(a.to(q.scalar_type()), mul(q, b.to(q.scalar_type())));
  }
  if (a.platform() == Platform::MPS) {
    auto aa = a.contiguous().to(ScalarType::Float32);
    auto bb = b.contiguous().to(ScalarType::Float32);
    return sub(aa, mul(trunc(div(aa, bb)), bb));
  }
  auto out = pluss::codem::factory::empty(SeriesIterator::broadcast_shape(a.sizes(), b.sizes()), promote_types(a.scalar_type(), b.scalar_type()), a.platform());
  if (a.platform() == Platform::CUDA) {
    const bool native_enabled = native::cuda::native_elementwise_enabled();
    const bool native_strict = native::cuda::native_elementwise_strict();
    const Series aa = a.contiguous().to(out.scalar_type());
    const Series bb = b.contiguous().to(out.scalar_type());
    const bool route_supported = native::cuda::supports_binary_elementwise(aa, bb);
    Series result = cuda_device_or_bridge_(
        "fmod",
        [&]() -> Series {
          return native::cuda::run_remainder(aa, bb, out, /*truncated=*/true) ? out : pluss::series::undefined();
        },
        [&]() {
          native::cpu::fmod(aa, bb, out);
          return out;
        });
    link_fmod_remainder_backward_(result, a, b, "fmod", /*truncated=*/true);
    return result;
  }
  require_backend_dispatch_supported_(a.platform(), "fmod");
  auto aa = a.contiguous().to(out.scalar_type());
  auto bb = b.contiguous().to(out.scalar_type());
  native::cpu::fmod(aa, bb, out);
  link_fmod_remainder_backward_(out, a, b, "fmod", /*truncated=*/true);
  return out;
}

Series remainder(const Series& a, const Series& b) {
  require_same_platform(a, b, "remainder");
  if (has_zero_integer_divisor(a, b)) {
    const auto fdt = a.platform() == Platform::MPS ? ScalarType::Float32 : ScalarType::Float64;
    return remainder(a.to(fdt), b.to(fdt));
  }
  if (mps_exact_int_pair(a, b)) {
    const Series q = mps_int_floor_divide(a, b);
    return sub(a.to(q.scalar_type()), mul(q, b.to(q.scalar_type())));
  }
  if (a.platform() == Platform::MPS) {
    auto aa = a.contiguous().to(ScalarType::Float32);
    auto bb = b.contiguous().to(ScalarType::Float32);
    return sub(aa, mul(floor(div(aa, bb)), bb));
  }
  auto out = pluss::codem::factory::empty(SeriesIterator::broadcast_shape(a.sizes(), b.sizes()), promote_types(a.scalar_type(), b.scalar_type()), a.platform());
  if (a.platform() == Platform::CUDA) {
    const bool native_enabled = native::cuda::native_elementwise_enabled();
    const bool native_strict = native::cuda::native_elementwise_strict();
    const Series aa = a.contiguous().to(out.scalar_type());
    const Series bb = b.contiguous().to(out.scalar_type());
    const bool route_supported = native::cuda::supports_binary_elementwise(aa, bb);
    Series result = cuda_device_or_bridge_(
        "remainder",
        [&]() -> Series {
          return native::cuda::run_remainder(aa, bb, out, /*truncated=*/false) ? out : pluss::series::undefined();
        },
        [&]() {
          native::cpu::remainder(aa, bb, out);
          return out;
        });
    link_fmod_remainder_backward_(result, a, b, "remainder", /*truncated=*/false);
    return result;
  }
  require_backend_dispatch_supported_(a.platform(), "remainder");
  auto aa = a.contiguous().to(out.scalar_type());
  auto bb = b.contiguous().to(out.scalar_type());
  native::cpu::remainder(aa, bb, out);
  link_fmod_remainder_backward_(out, a, b, "remainder", /*truncated=*/false);
  return out;
}

Series rsqrt(const Series& a) {
  if (a.platform() == Platform::CUDA && dtype_of(a.scalar_type()).is_complex()) return reciprocal(sqrt(a));
  Series out = (a.platform() == Platform::MPS)
                   ? reciprocal(sqrt(a.contiguous().to(mps_float32_fallback_valid_(a.scalar_type()) ? ScalarType::Float32 : a.scalar_type())))
                   : pluss::codem::factory::empty(a.sizes(), promote_types(a.scalar_type(), ScalarType::Float32), a.platform());
  if (a.platform() != Platform::MPS) {
    if (a.platform() == Platform::CUDA) {
      const bool native_enabled = native::cuda::native_elementwise_enabled();
      const bool native_strict = native::cuda::native_elementwise_strict();
      const bool route_supported = native::cuda::supports_unary_elementwise(a);
      if (native_enabled && route_supported) {
        const Series aa = a.contiguous().to(out.scalar_type());
        if (!native::cuda::run_unary_elementwise(native::cpu::UnaryOpId::Rsqrt, aa, out)) {
          PLUSS_FAIL("rsqrt: native CUDA elementwise kernel launch failed");
        }
      } else {
        out = cuda_route_or_bridge_(
            "rsqrt",
            native_enabled,
            native_strict,
            route_supported,
            [&]() {
              const Series aa = a.contiguous().to(out.scalar_type());
              native::cpu::rsqrt(aa, out);
              return out;
            });
      }
    } else {
      require_backend_dispatch_supported_(a.platform(), "rsqrt");
      auto aa = a.contiguous().to(out.scalar_type());
      native::cpu::rsqrt(aa, out);
    }
  }
  maybe_link_unary_rule_(out, a, "rsqrt", autodiff_unary::Rule::Rsqrt);
  return out;
}
Series log2(const Series& a) {
  if (a.platform() == Platform::CUDA && dtype_of(a.scalar_type()).is_complex()) {
    return div(log(a), scalar_like_(a, 0.69314718055994530942));
  }
  if (a.platform() == Platform::MPS) {
    auto aa = (a.scalar_type() == ScalarType::Complex64) ? a.contiguous() : a.contiguous().to(ScalarType::Float32);
    const Series ln2 = scalar_like_(aa, 0.69314718055994530942);
    return div(log(aa), ln2);
  }
  auto out = pluss::codem::factory::empty(a.sizes(), promote_types(a.scalar_type(), ScalarType::Float32), a.platform());
  if (a.platform() == Platform::CUDA) {
    const Series aa = a.contiguous().to(out.scalar_type());
    PLUSS_CHECK(native::cuda::run_math(native::cuda::MathOp::Log2, aa, aa, out),
                "log2: no CUDA kernel for this dtype");
  } else {
    require_backend_dispatch_supported_(a.platform(), "log2");
    auto aa = a.contiguous().to(out.scalar_type());
    native::cpu::log2(aa, out);
  }
  maybe_link_unary_rule_(out, a, "log2", autodiff_unary::Rule::Log2);
  return out;
}
Series log10(const Series& a) {
  if (a.platform() == Platform::CUDA && dtype_of(a.scalar_type()).is_complex()) {
    return div(log(a), scalar_like_(a, 2.30258509299404568402));
  }
  if (a.platform() == Platform::MPS) {
    auto aa = (a.scalar_type() == ScalarType::Complex64) ? a.contiguous() : a.contiguous().to(ScalarType::Float32);
    const Series ln10 = scalar_like_(aa, 2.30258509299404568402);
    return div(log(aa), ln10);
  }
  auto out = pluss::codem::factory::empty(a.sizes(), promote_types(a.scalar_type(), ScalarType::Float32), a.platform());
  if (a.platform() == Platform::CUDA) {
    const Series aa = a.contiguous().to(out.scalar_type());
    PLUSS_CHECK(native::cuda::run_math(native::cuda::MathOp::Log10, aa, aa, out),
                "log10: no CUDA kernel for this dtype");
  } else {
    require_backend_dispatch_supported_(a.platform(), "log10");
    auto aa = a.contiguous().to(out.scalar_type());
    native::cpu::log10(aa, out);
  }
  maybe_link_unary_rule_(out, a, "log10", autodiff_unary::Rule::Log10);
  return out;
}
Series exp2(const Series& a) {
  if ((a.platform() == Platform::CPU || a.platform() == Platform::CUDA) && dtype_of(a.scalar_type()).is_complex()) {
    return exp(mul(a, scalar_like_(a, 0.69314718055994530942)));
  }
  if (a.platform() == Platform::MPS) {
    auto aa = (a.scalar_type() == ScalarType::Complex64) ? a.contiguous() : a.contiguous().to(ScalarType::Float32);
    const Series ln2 = scalar_like_(aa, 0.69314718055994530942);
    return exp(mul(aa, ln2));
  }
  auto out = pluss::codem::factory::empty(a.sizes(), promote_types(a.scalar_type(), ScalarType::Float32), a.platform());
  if (a.platform() == Platform::CUDA) {
    const Series aa = a.contiguous().to(out.scalar_type());
    PLUSS_CHECK(native::cuda::run_math(native::cuda::MathOp::Exp2, aa, aa, out),
                "exp2: no CUDA kernel for this dtype");
  } else {
    require_backend_dispatch_supported_(a.platform(), "exp2");
    auto aa = a.contiguous().to(out.scalar_type());
    native::cpu::exp2(aa, out);
  }
  maybe_link_unary_rule_(out, a, "exp2", autodiff_unary::Rule::Exp2);
  return out;
}
Series cbrt(const Series& a) {
  if (a.platform() == Platform::CPU && dtype_of(a.scalar_type()).is_complex())
    return pow(a, 1.0 / 3.0);  // principal branch
  if (a.platform() == Platform::MPS) {
    auto aa = a.contiguous().to(ScalarType::Float32);
    const Series one_third = scalar_like_(aa, 0.33333333333333333333);
    // pow() of a negative base is NaN: take the root of the magnitude and keep the sign.
    return where(lt(aa, scalar_like_(aa, 0.0)), neg(pow(neg(aa), one_third)), pow(aa, one_third));
  }
  auto out = pluss::codem::factory::empty(a.sizes(), promote_types(a.scalar_type(), ScalarType::Float32), a.platform());
  if (a.platform() == Platform::CUDA) {
    const Series aa = a.contiguous().to(out.scalar_type());
    PLUSS_CHECK(native::cuda::run_math(native::cuda::MathOp::Cbrt, aa, aa, out),
                "cbrt: no CUDA kernel for this dtype");
  } else {
    require_backend_dispatch_supported_(a.platform(), "cbrt");
    auto aa = a.contiguous().to(out.scalar_type());
    native::cpu::cbrt(aa, out);
  }
  // d/dx cbrt(x) = 1 / (3 * cbrt(x)^2); vertical tangent (inf) at x = 0.
  maybe_link_unary_rule_(out, a, "cbrt", autodiff_unary::Rule::Cbrt);
  return out;
}
Series square(const Series& a) {
  if (cpu_unsigned(a) || cpu_fp8(a)) return mul(a, a);
  if (a.scalar_type() == ScalarType::Bool) return square(a.to(ScalarType::Int64));  // bool squares as integers (as ATen)
  Series out = pluss::codem::factory::empty(a.sizes(), a.scalar_type(), a.platform());
  if (a.platform() == Platform::MPS && (a.scalar_type() == ScalarType::Float32 || a.scalar_type() == ScalarType::Complex64 ||
                                          is_int_value_dtype_(a.scalar_type()))) {
    auto aa = a.contiguous();
    out = mul(aa, aa);
  } else {
    if (a.platform() == Platform::CUDA) {
      const bool native_enabled = native::cuda::native_elementwise_enabled();
      const bool native_strict = native::cuda::native_elementwise_strict();
      const bool route_supported = native::cuda::supports_unary_elementwise(a);
      out = cuda_device_or_bridge_(
        "square",
        [&]() -> Series {
            Series r = pluss::codem::factory::empty(a.sizes(), a.scalar_type(), a.platform());
            return native::cuda::run_binary_elementwise(native::cpu::BinaryOpId::Mul, a, a, r) ? r
                                                                                               : pluss::series::undefined();
        },
        [&]() {
            Series out_local = pluss::codem::factory::empty(a.sizes(), a.scalar_type(), a.platform());
            auto aa = a.contiguous();
            native::cpu::square(aa, out_local);
            return out_local;
          });
    } else {
      require_backend_dispatch_supported_(a.platform(), "square");
      out = pluss::codem::factory::empty(a.sizes(), a.scalar_type(), a.platform());
      auto aa = a.contiguous();
      native::cpu::square(aa, out);
    }
  }
  if (series_tape::recording_enabled() &&
      series_tape::tracks_slope(a) &&
      a.platform() == Platform::MPS) {
    // Snapshot tracked MPS inputs used in backward formulas so gradient
    // replay does not depend on transient alias lifetimes.
    const Series a_snapshot = a.clone();
    maybe_link_unary_op_(out, a, [a_snapshot, out = series_tape::SavedOutput(out)](const Series& g) {
      Series grad = autodiff_unary::apply(
          autodiff_unary::Rule::Square, g, a_snapshot, out);
      if (a_snapshot.platform() == Platform::MPS) {
        // Force materialization before parent accumulation to avoid transient
        // MPS alias/cache hazards across adjacent backward nodes.
        { const ::pluss::detail::ResultRead sync_; (void)static_cast<const Series&>(grad).raw_data(); }
      }
      return grad;
    });
  } else {
    maybe_link_unary_rule_(out, a, "square", autodiff_unary::Rule::Square);
  }
  return out;
}

Series nan_to_num(const Series& a, double nan, double posinf, double neginf) {
  if (a.platform() == Platform::MPS && a.scalar_type() == ScalarType::Float32) {
    auto aa = a.contiguous();
    const Series nan_s = scalar_like_(aa, nan);
    const Series posinf_s = scalar_like_(aa, posinf);
    const Series neginf_s = scalar_like_(aa, neginf);
    const Series zero = scalar_like_(aa, 0.0);

    Series out = where(isnan(aa), nan_s, aa);
    const Series inf_mask = isinf(aa);
    out = where(logical_and(inf_mask, gt(aa, zero)), posinf_s, out);
    out = where(logical_and(inf_mask, lt(aa, zero)), neginf_s, out);
    return out;
  }
  if (a.platform() == Platform::CUDA) {
    Series out = a.detach().clone();
    if (a.scalar_type() != ScalarType::Bool && !is_int_value_dtype_(a.scalar_type())) {
      const Series zero = scalar_like_(out, 0.0);
      out = where(isnan(out), scalar_like_(out, nan), out);
      out = where(logical_and(isinf(out), gt(out, zero)), scalar_like_(out, posinf), out);
      out = where(logical_and(isinf(out), lt(out, zero)), scalar_like_(out, neginf), out);
    }
    maybe_link_unary_op_(out, a, "nan_to_num", [a](const Series& g) {
      return mul(g, isfinite(a).to(g.scalar_type()));
    });
    return out;
  }
  require_backend_dispatch_supported_(a.platform(), "nan_to_num");
  auto out = pluss::codem::factory::empty(a.sizes(), a.scalar_type(), a.platform());
  auto aa = a.contiguous();
  native::cpu::nan_to_num(aa, nan, posinf, neginf, out);
  maybe_link_unary_op_(out, a, "nan_to_num", [a](const Series& g) {
    return mul(g, isfinite(a).to(g.scalar_type()));
  });
  return out;
}
Series& nan_to_num_(Series& a, double nan, double posinf, double neginf) {
  if (a.platform() == Platform::MPS && a.scalar_type() == ScalarType::Float32) {
    a = nan_to_num(a, nan, posinf, neginf);
    return a;
  }
  if (a.platform() == Platform::CUDA) {
    a = nan_to_num(a, nan, posinf, neginf);
    return a;
  }
  require_backend_dispatch_supported_(a.platform(), "nan_to_num_");
  auto aa = a.contiguous();
  Series out = pluss::codem::factory::empty(aa.sizes(), aa.scalar_type(), aa.platform());
  native::cpu::nan_to_num(aa, nan, posinf, neginf, out);
  aa.copy_(out);
  // copy back into original view if needed
  if (!a.is_contiguous()) a.copy_(aa);
  return a;
}

Series clamp_min(const Series& a, double lo) {
  if (a.platform() == Platform::MPS && is_int_value_dtype_(a.scalar_type())) {
    return maximum(a, scalar_like_(a, std::trunc(lo))); // an integer tensor takes its bound truncated toward zero, as on the CPU
  }
  if (a.platform() == Platform::MPS) {
    if (a.scalar_type() == ScalarType::Float32) {
      return maximum(a, scalar_like_(a, lo));
    }
    const bool supports_f32_lane =
        mps_exact_f32_roundtrip_lane_dtype_(a.scalar_type()) ||
        a.scalar_type() == ScalarType::Int32;
    require_mps_support_or_policy_(supports_f32_lane, "clamp_min");
    if (supports_f32_lane) {
      const Series aa_f = a.to(ScalarType::Float32).contiguous();
      return maximum(aa_f, scalar_like_(aa_f, lo)).to(a.scalar_type());
    }
  }
  if (a.platform() == Platform::CUDA) {
    const bool native_enabled = native::cuda::native_elementwise_enabled();
    const bool native_strict = native::cuda::native_elementwise_strict();
    const bool route_supported = native::cuda::supports_unary_elementwise(a);
    Series out = cuda_device_or_bridge_(
        "clamp_min",
        [&]() -> Series {
          return device_clamp_(a, lo, std::numeric_limits<double>::infinity());
        },
        [&]() {
          Series out = pluss::codem::factory::empty(a.sizes(), a.scalar_type(), a.platform());
          auto aa = a.contiguous();
          native::cpu::clamp_min(aa, lo, out);
          return out;
        });
    // No gradient registration existed on this path at all until this fix
    // (the MPS branches above are already correctly differentiable via
    // maximum()'s own gradient, which this path doesn't go through).
    // Inclusive at the boundary: d/dx clamp_min(x, lo) = 1 for x >= lo, so
    // that combined with relu(x)'s own (exclusive) backward, elu(x) =
    // relu(x) + alpha*(exp(clamp_max(x,0))-1) has a single, correct
    // derivative of 1 at x == 0 from both branches, matching ELU's true
    // (continuously differentiable) derivative there.
    maybe_link_unary_op_(out, a, "clamp_min", [a, lo](const Series& g) {
      return mul(g, ge(a, scalar_like_(a, lo)).to(g.scalar_type()));
    });
    return out;
  }
  require_backend_dispatch_supported_(a.platform(), "clamp_min");
  auto out = pluss::codem::factory::empty(a.sizes(), a.scalar_type(), a.platform());
  auto aa = a.contiguous();
  native::cpu::clamp_min(aa, lo, out);
  maybe_link_unary_op_(out, a, "clamp_min", [a, lo](const Series& g) {
    return mul(g, ge(a, scalar_like_(a, lo)).to(g.scalar_type()));
  });
  return out;
}
Series& clamp_min_(Series& a, double lo) {
  if (a.platform() == Platform::MPS) {
    a = clamp_min(a, lo);
    return a;
  }
  if (a.platform() == Platform::CUDA) {
    a = clamp_min(a, lo);
    return a;
  }
  require_backend_dispatch_supported_(a.platform(), "clamp_min_");
  auto aa = a.contiguous();
  Series out = pluss::codem::factory::empty(aa.sizes(), aa.scalar_type(), aa.platform());
  native::cpu::clamp_min(aa, lo, out);
  aa.copy_(out);
  if (!a.is_contiguous()) a.copy_(aa);
  return a;
}

Series clamp_max(const Series& a, double hi) {
  if (a.platform() == Platform::MPS && is_int_value_dtype_(a.scalar_type())) {
    return minimum(a, scalar_like_(a, std::trunc(hi)));
  }
  if (a.platform() == Platform::MPS) {
    if (a.scalar_type() == ScalarType::Float32) {
      return minimum(a, scalar_like_(a, hi));
    }
    const bool supports_f32_lane =
        mps_exact_f32_roundtrip_lane_dtype_(a.scalar_type()) ||
        a.scalar_type() == ScalarType::Int32;
    require_mps_support_or_policy_(supports_f32_lane, "clamp_max");
    if (supports_f32_lane) {
      const Series aa_f = a.to(ScalarType::Float32).contiguous();
      return minimum(aa_f, scalar_like_(aa_f, hi)).to(a.scalar_type());
    }
  }
  if (a.platform() == Platform::CUDA) {
    const bool native_enabled = native::cuda::native_elementwise_enabled();
    const bool native_strict = native::cuda::native_elementwise_strict();
    const bool route_supported = native::cuda::supports_unary_elementwise(a);
    Series out = cuda_device_or_bridge_(
        "clamp_max",
        [&]() -> Series {
          return device_clamp_(a, -std::numeric_limits<double>::infinity(), hi);
        },
        [&]() {
          Series out = pluss::codem::factory::empty(a.sizes(), a.scalar_type(), a.platform());
          auto aa = a.contiguous();
          native::cpu::clamp_max(aa, hi, out);
          return out;
        });
    // No gradient registration existed on this path at all until this fix
    // (the MPS branches above are already correctly differentiable via
    // minimum()'s own gradient, which this path doesn't go through).
    // Inclusive at the boundary: d/dx clamp_max(x, hi) = 1 for x <= hi --
    // see clamp_min's identical note for why this specific convention
    // matters for elu(x)'s own correctness at x == 0.
    maybe_link_unary_op_(out, a, "clamp_max", [a, hi](const Series& g) {
      return mul(g, le(a, scalar_like_(a, hi)).to(g.scalar_type()));
    });
    return out;
  }
  require_backend_dispatch_supported_(a.platform(), "clamp_max");
  auto out = pluss::codem::factory::empty(a.sizes(), a.scalar_type(), a.platform());
  auto aa = a.contiguous();
  native::cpu::clamp_max(aa, hi, out);
  maybe_link_unary_op_(out, a, "clamp_max", [a, hi](const Series& g) {
    return mul(g, le(a, scalar_like_(a, hi)).to(g.scalar_type()));
  });
  return out;
}
Series& clamp_max_(Series& a, double hi) {
  if (a.platform() == Platform::MPS) {
    a = clamp_max(a, hi);
    return a;
  }
  if (a.platform() == Platform::CUDA) {
    a = clamp_max(a, hi);
    return a;
  }
  require_backend_dispatch_supported_(a.platform(), "clamp_max_");
  auto aa = a.contiguous();
  Series out = pluss::codem::factory::empty(aa.sizes(), aa.scalar_type(), aa.platform());
  native::cpu::clamp_max(aa, hi, out);
  aa.copy_(out);
  if (!a.is_contiguous()) a.copy_(aa);
  return a;
}


Series masked_scatter(const Series& a, const Series& mask, const Series& src) {
  require_same_platform(a, mask, "masked_scatter");
  require_same_platform(a, src, "masked_scatter");
  Series out = a.clone();
  masked_scatter_(out, mask, src);
  if (series_tape::recording_enabled()) {
    const bool track_a = series_tape::tracks_slope(a);
    const bool track_src = series_tape::tracks_slope(src);
    if (track_a || track_src) {
      auto link = std::make_shared<series_tape::SourceLink>();
      link->op_name = "masked_scatter";
      link->parents = {a, src};
      link->propagate = [a, mask, src, track_a, track_src](const Series& out_sens) {
        if (track_a) {
          Series grad_a = masked_fill(out_sens, mask, 0.0);
          if (grad_a.scalar_type() != a.scalar_type()) grad_a = grad_a.to(a.scalar_type());
          if (grad_a.platform() != a.platform()) grad_a = grad_a.to(a.platform());
          series_tape::accumulate_sensitivity(a, grad_a);
        }
        if (track_src) {
          Series grad_src = masked_select(out_sens, mask).reshape(src.sizes());
          if (grad_src.scalar_type() != src.scalar_type()) grad_src = grad_src.to(src.scalar_type());
          if (grad_src.platform() != src.platform()) grad_src = grad_src.to(src.platform());
          series_tape::accumulate_sensitivity(src, grad_src);
        }
      };
      series_tape::bind_source_link(out, std::move(link));
    }
  }
  return out;
}

Series& masked_scatter_(Series& a, const Series& mask, const Series& src) {
  PLUSS_CHECK(mask.scalar_type() == ScalarType::Bool, "masked_scatter_: mask must be bool");
  require_same_platform(a, mask, "masked_scatter_");
  require_same_platform(a, src, "masked_scatter_");
  if (a.platform() == Platform::MPS) {
    PLUSS_CHECK(a.is_contiguous(), "masked_scatter_: requires contiguous Series on MPS");
    auto shape = SeriesIterator::broadcast_shape(a.sizes(), mask.sizes());
    PLUSS_CHECK(a.sizes().size() == shape.size(),
                "masked_scatter_: shape mismatch (require a already broadcasted)");
    PLUSS_CHECK(std::equal(a.sizes().begin(), a.sizes().end(), shape.begin()),
                "masked_scatter_: shape mismatch (require a already broadcasted)");
    const std::array<std::int64_t, 1> flat_shape{{a.numel()}};
    const Series mm_flat = mask.expand(shape, true).contiguous().reshape(std::span<const std::int64_t>(flat_shape.data(), flat_shape.size()));
    const Series nz2d = nonzero(mm_flat);
    const std::int64_t count = nz2d.numel();
    PLUSS_CHECK(src.numel() >= count, "masked_scatter_: source has fewer elements than the mask chooses");
    if (count == 0) {
      return a;
    }
    const Series idx = nz2d.squeeze(-1).contiguous().clone();
    const std::array<std::int64_t, 1> src_shape{{count}};
    const std::array<std::int64_t, 1> all_shape{{src.numel()}};  // a longer source gives its first `count` elements
    const Series ss = src.contiguous().reshape(std::span<const std::int64_t>(all_shape.data(), all_shape.size()))
                          .slice(0, 0, count).contiguous().to(a.scalar_type()).reshape(std::span<const std::int64_t>(src_shape.data(), src_shape.size()));
    Series a_flat = a.reshape(std::span<const std::int64_t>(flat_shape.data(), flat_shape.size()));
    a_flat = scatter(a_flat, 0, idx, ss);
    { const ::pluss::detail::ResultRead sync_; (void)static_cast<const Series&>(a_flat).raw_data(); }
    a = a_flat.reshape(shape);
    return a;
  }
  auto cpu_apply = [&](Series& target) -> Series& {
    auto shape = SeriesIterator::broadcast_shape(target.sizes(), mask.sizes());
    PLUSS_CHECK(std::equal(target.sizes().begin(), target.sizes().end(), shape.begin(), shape.end()),
                "masked_scatter_: shape mismatch (require a already broadcasted)");
    auto mm = mask.expand(shape, true).contiguous();
    const bool* mp = reinterpret_cast<const bool*>(mm.raw_data());
    const auto n = target.numel();
    std::int64_t count = 0;
    for (std::int64_t i = 0; i < n; ++i) {
      if (mp[i]) ++count;
    }
    PLUSS_CHECK(src.numel() >= count, "masked_scatter_: source has fewer elements than the mask chooses");
    auto ss = src.contiguous().to(target.scalar_type());

    const auto item = target.dtype().itemsize;
    std::byte* ap = reinterpret_cast<std::byte*>(target.raw_mutable_data());
    const std::byte* sp = ss.raw_data();
    std::int64_t j = 0;
    for (std::int64_t i = 0; i < n; ++i) {
      if (!mp[i]) continue;
      std::memcpy(ap + i * item, sp + j * item, (std::size_t)item);
      ++j;
    }
    return target;
  };

  if (a.platform() == Platform::CUDA) {
    const Series chosen = mask.expand(a.sizes()).contiguous();
    const Series positions = nonzero(chosen.reshape({chosen.numel()}));
    const std::int64_t count = positions.sizes()[0];
    PLUSS_CHECK(src.numel() >= count, "masked_scatter_: source has fewer elements than the mask chooses");
    if (count > 0) {
      const std::vector<Series> flat_index{positions.reshape({count})};
      const Series values = src.detach().contiguous().reshape({src.numel()}).slice(0, 0, count).to(a.scalar_type());
      const Series flat = a.detach().contiguous().reshape({a.numel()});
      a.copy_(native::cpu::index_put(flat, flat_index, values, false).reshape(a.sizes()));
    }
    return a;
  }

  require_backend_dispatch_supported_(a.platform(), "masked_scatter_");
  cpu_apply(a);
  return a;
}

static std::int64_t read_i64_element(const Series& x, std::int64_t i) {
  switch (x.scalar_type()) {
    case ScalarType::Bool: return reinterpret_cast<const std::uint8_t*>(x.raw_data())[i] ? 1 : 0;
    case ScalarType::UInt8: return reinterpret_cast<const std::uint8_t*>(x.raw_data())[i];
    case ScalarType::UInt16: return reinterpret_cast<const std::uint16_t*>(x.raw_data())[i];
    case ScalarType::UInt32: return static_cast<std::int64_t>(reinterpret_cast<const std::uint32_t*>(x.raw_data())[i]);
    case ScalarType::UInt64: return static_cast<std::int64_t>(reinterpret_cast<const std::uint64_t*>(x.raw_data())[i]);
    case ScalarType::Int8: return reinterpret_cast<const std::int8_t*>(x.raw_data())[i];
    case ScalarType::Int16: return reinterpret_cast<const std::int16_t*>(x.raw_data())[i];
    case ScalarType::Int32: return reinterpret_cast<const std::int32_t*>(x.raw_data())[i];
    case ScalarType::Int64: return reinterpret_cast<const std::int64_t*>(x.raw_data())[i];
    default: PLUSS_FAIL("read_i64_element: expected integral/bool dtype");
  }
}

Series unique(const Series& a, bool sorted) {
  if ((a.scalar_type() == ScalarType::Bool || (dtype_of(a.scalar_type()).is_integral() &&
      a.scalar_type() != ScalarType::Int64)))  // the values keep the input's integer dtype (as ATen)
    return unique(a.to(ScalarType::Int64), sorted).to(a.scalar_type());
  if (a.platform() == Platform::CUDA && sorted) {  // the native pass returns the values ascending
    const bool native_enabled = native::cuda::native_counting_enabled();
    const bool native_strict = native::cuda::native_counting_strict();
    const bool route_supported = native::cuda::supports_unique_counting(a, sorted);
    return cuda_device_or_bridge_(
        "unique",
        [&]() -> Series {
          return native::cuda::run_unique(a);
        },
        [&]() {
          const Series cpu = a.to(Platform::CPU);
          return unique(cpu, sorted).to(Platform::CUDA);
        });
  }

  // Integer ranges decide the route. Non-negative integers of moderate size use the native counting pass (no cast lane,
  // strict-native friendly). Otherwise the device sorts: MPS sorts int64 through a 32-bit lane, so int64 values outside
  // the int32 range go to the host (they would silently come back wrong).
  std::int64_t int_lo = 0;
  std::int64_t int_hi = 0;
  const bool integral_input = a.scalar_type() == ScalarType::Int64 || a.scalar_type() == ScalarType::Int32;
  if (a.platform() == Platform::MPS && integral_input && a.numel() > 0) {
    int_lo = a.min().item<std::int64_t>();
    int_hi = a.max().item<std::int64_t>();
  }
  const bool int_counting_route = integral_input && a.numel() > 0 && int_lo >= 0 && int_hi < (std::int64_t{1} << 22);
  if (a.platform() == Platform::MPS && sorted && int_counting_route) {
    auto x = (a.dim() == 1) ? a.contiguous() : a.reshape({a.numel()}).contiguous();
    if (x.scalar_type() == ScalarType::Int32) {
      x = x.to(ScalarType::Int64);
    }
    auto counts = bincount(x, 0);
    auto present = counts.to(ScalarType::Float32).gt(0.0);
    auto nz = nonzero(present);
    if (nz.numel() == 0) {
      return pluss::codem::factory::empty({0}, ScalarType::Int64, Platform::MPS);
    }
    return nz.squeeze(-1).to(ScalarType::Int64);
  }
  if (a.platform() == Platform::MPS && sorted) {
    // Stay on the device: sort, keep the first of every run of equal values (NaNs count as one value), and compact with
    // a mask. Reading the mask's count back is the one host sync, and an output of data-dependent length needs it anyway.
    const Series x = (a.dim() == 1) ? a.contiguous() : a.reshape({a.numel()}).contiguous();
    const auto n = x.numel();
    if (n <= 1) {
      return x.clone();
    }
    const Series ordered = x.sort(0);
    const Series position = pluss::series::arange(0, n, ScalarType::Int64).to(Platform::MPS);
    const Series before = ordered.index_select(0, clamp_min(sub(position, scalar_like_(position, 1.0)), 0.0));
    Series starts_run = ne(ordered, before);
    if (dtype_of(x.scalar_type()).is_floating()) {
      starts_run = logical_and(starts_run, logical_not(logical_and(isnan(ordered), isnan(before))));
    }
    const Series keep = logical_or(starts_run, eq(position, scalar_like_(position, 0.0)));
    return ordered.masked_select(keep);
  }
  if (a.platform() == Platform::MPS || a.platform() == Platform::CUDA) {
    // In order of first appearance: a stable sort keeps the earliest of every run first; its positions, sorted, give
    // the values back in the order they were met.
    const Series x = (a.dim() == 1) ? a.contiguous() : a.reshape({a.numel()}).contiguous();
    const auto n = x.numel();
    if (n <= 1) {
      return x.clone();
    }
    const Series order = x.argsort(0, /*descending=*/false, /*stable=*/true);
    const Series ordered = x.index_select(0, order);
    const Series position = pluss::series::arange(0, n, ScalarType::Int64).to(a.platform());
    const Series before = ordered.index_select(0, clamp_min(sub(position, scalar_like_(position, 1.0)), 0.0));
    Series starts_run = ne(ordered, before);
    if (dtype_of(x.scalar_type()).is_floating()) {
      starts_run = logical_and(starts_run, logical_not(logical_and(isnan(ordered), isnan(before))));
    }
    const Series keep = logical_or(starts_run, eq(position, scalar_like_(position, 0.0)));
    return x.index_select(0, order.masked_select(keep).sort(0));
  }

  auto x = (a.dim() == 1) ? a.contiguous() : a.reshape({a.numel()}).contiguous();
  // For float NaN: treat NaNs as equal for uniqueness, similar to Torch's default behavior in CPU path.
  // We'll normalize by mapping NaNs to a single sentinel during comparison but keep original values.
  if (x.scalar_type() == ScalarType::Float32) {
    const auto* p = reinterpret_cast<const float*>(x.raw_data());
    std::vector<float> v(p, p + x.numel());
    std::vector<float> out_vec;
    if (sorted) {
      std::sort(v.begin(), v.end(), [](float u,float w){
        const bool un = std::isnan(u), wn = std::isnan(w);
        if (un && wn) return false;
        if (un) return false;
        if (wn) return true;
        return u < w;
      });
      v.erase(std::unique(v.begin(), v.end(), [](float u,float w){
        const bool un = std::isnan(u), wn = std::isnan(w);
        if (un && wn) return true;
        return u == w;
      }), v.end());
      out_vec = std::move(v);
    } else {
      out_vec.reserve(v.size());
      std::unordered_set<std::uint32_t> seen;
      seen.reserve(v.size() * 2 + 1);
      for (float val : v) {
        std::uint32_t bits = 0;
        if (std::isnan(val)) {
          bits = 0x7fc00000U;
        } else if (val == 0.0f) {
          bits = 0U;
        } else {
          std::memcpy(&bits, &val, sizeof(bits));
        }
        if (seen.insert(bits).second) {
          out_vec.push_back(val);
        }
      }
    }
    const std::array<std::int64_t, 1> os{{(std::int64_t)out_vec.size()}};
    Series out = pluss::codem::factory::empty(std::span<const std::int64_t>(os.data(), os.size()), ScalarType::Float32, x.platform());
    std::memcpy(out.raw_mutable_data(), out_vec.data(), out_vec.size()*sizeof(float));
    return out;
  }
  if (x.scalar_type() == ScalarType::Float64) {
    const auto* p = reinterpret_cast<const double*>(x.raw_data());
    std::vector<double> v(p, p + x.numel());
    std::vector<double> out_vec;
    if (sorted) {
      std::sort(v.begin(), v.end(), [](double u,double w){
        const bool un = std::isnan(u), wn = std::isnan(w);
        if (un && wn) return false;
        if (un) return false;
        if (wn) return true;
        return u < w;
      });
      v.erase(std::unique(v.begin(), v.end(), [](double u,double w){
        const bool un = std::isnan(u), wn = std::isnan(w);
        if (un && wn) return true;
        return u == w;
      }), v.end());
      out_vec = std::move(v);
    } else {
      out_vec.reserve(v.size());
      std::unordered_set<std::uint64_t> seen;
      seen.reserve(v.size() * 2 + 1);
      for (double val : v) {
        std::uint64_t bits = 0;
        if (std::isnan(val)) {
          bits = 0x7ff8000000000000ULL;
        } else if (val == 0.0) {
          bits = 0ULL;
        } else {
          std::memcpy(&bits, &val, sizeof(bits));
        }
        if (seen.insert(bits).second) {
          out_vec.push_back(val);
        }
      }
    }
    const std::array<std::int64_t, 1> os{{(std::int64_t)out_vec.size()}};
    Series out = pluss::codem::factory::empty(std::span<const std::int64_t>(os.data(), os.size()), ScalarType::Float64, x.platform());
    std::memcpy(out.raw_mutable_data(), out_vec.data(), out_vec.size()*sizeof(double));
    return out;
  }
  // Integer/bool path
  auto st = x.scalar_type();
  PLUSS_CHECK(dtype_of(st).is_integral() || st == ScalarType::Bool, "unique: dtype not supported");
  std::vector<std::int64_t> vv;
  vv.reserve((std::size_t)x.numel());
  for (std::int64_t i=0;i<x.numel();++i) vv.push_back(read_i64_element(x, i));
  std::vector<std::int64_t> out_v;
  if (sorted) {
    std::sort(vv.begin(), vv.end());
    vv.erase(std::unique(vv.begin(), vv.end()), vv.end());
    out_v = std::move(vv);
  } else {
    out_v.reserve(vv.size());
    std::unordered_set<std::int64_t> seen;
    seen.reserve(vv.size() * 2 + 1);
    for (std::int64_t val : vv) {
      if (seen.insert(val).second) {
        out_v.push_back(val);
      }
    }
  }
  const std::array<std::int64_t, 1> os{{(std::int64_t)out_v.size()}};
  Series out = pluss::codem::factory::empty(std::span<const std::int64_t>(os.data(), os.size()), ScalarType::Int64, x.platform());
  auto* op = reinterpret_cast<std::int64_t*>(out.raw_mutable_data());
  for (std::size_t i=0;i<out_v.size();++i) op[i]=out_v[i];
  return out;
}

namespace {

inline std::uint64_t unique_mix64_(std::uint64_t x) {
  x += 0x9e3779b97f4a7c15ULL;
  x = (x ^ (x >> 30)) * 0xbf58476d1ce4e5b9ULL;
  x = (x ^ (x >> 27)) * 0x94d049bb133111ebULL;
  return x ^ (x >> 31);
}

inline std::uint64_t canonical_f32_bits_(float v) {
  if (std::isnan(v)) return 0x7fc00000ULL;
  std::uint32_t bits = 0;
  std::memcpy(&bits, &v, sizeof(bits));
  return static_cast<std::uint64_t>(bits);
}

inline std::uint64_t canonical_f64_bits_(double v) {
  if (std::isnan(v)) return 0x7ff8000000000000ULL;
  std::uint64_t bits = 0;
  std::memcpy(&bits, &v, sizeof(bits));
  return bits;
}

struct UniqueDimResult_ {
  Series values = pluss::series::undefined();
  Series inverse = pluss::series::undefined();
  Series counts = pluss::series::undefined();
};

inline std::uint64_t hash_row_bytes_fast_(const std::uint8_t* p, std::size_t n) {
  std::uint64_t h = 0xcbf29ce484222325ULL;
  std::size_t k = 0;
  for (; k + sizeof(std::uint64_t) <= n; k += sizeof(std::uint64_t)) {
    std::uint64_t word = 0;
    std::memcpy(&word, p + k, sizeof(word));
    h ^= unique_mix64_(word);
    h *= 0x100000001b3ULL;
  }
  for (; k < n; ++k) {
    h ^= static_cast<std::uint64_t>(p[k]);
    h *= 0x100000001b3ULL;
  }
  return h;
}

// The order that sorts rows (dim 0 of a 2-D key matrix) lexicographically: stable sorts from the last column to the first.
Series lexicographic_order_(const Series& keys) {
  Series order = pluss::codem::factory::arange(0, static_cast<double>(keys.size(0)), 1, ScalarType::Int64, keys.platform());
  for (std::int64_t k = keys.size(1) - 1; k >= 0; --k) {
    const Series column = keys.select(1, k).index_select(0, order).contiguous();
    order = order.index_select(0, column.argsort(0, false, true)).contiguous();
  }
  return order;
}

// True where each row of `rows` differs from the row before it (the first row always does). NaN equals NaN.
Series starts_of_runs_(const Series& rows) {
  const std::int64_t n = rows.size(0);
  Series first = pluss::codem::factory::ones({1}, ScalarType::Int64).to(rows.platform());
  if (n == 1) return first;
  const Series now = rows.slice(0, 1, n, 1).contiguous(), before = rows.slice(0, 0, n - 1, 1).contiguous();
  Series differs = now.ne(before);
  if (rows.dtype().is_floating()) differs = differs.logical_and(now.isnan().logical_and(before.isnan()).logical_not());
  differs = differs.to(ScalarType::Int64).reshape({n - 1, rows.numel() / n});
  const Series any = differs.sum(1).gt(0).to(ScalarType::Int64).contiguous();
  return pluss::series::unite({first, any}, 0).contiguous();
}

UniqueDimResult_ unique_dim_device_(const Series& a, std::int64_t dim, bool sorted, bool need_inverse, bool need_counts) {
  const std::int64_t nd = a.dim();
  PLUSS_CHECK(nd > 0, "unique(dim): expected rank >= 1");
  if (dim < 0) dim += nd;
  PLUSS_CHECK(dim >= 0 && dim < nd, "unique(dim): dim out of range");
  const Platform where = a.platform();

  Series x = a.detach();
  if (dim != 0) x = x.transpose(0, dim);
  x = x.contiguous();
  const std::int64_t rows = x.size(0);
  const auto index_of = [&](const Series& s) { return s.to(ScalarType::Int64).contiguous(); };
  const auto back = [&](const Series& values) { return dim == 0 ? values : values.transpose(0, dim).contiguous(); };

  UniqueDimResult_ out{};
  if (rows == 0) {
    out.values = back(x);
    if (need_inverse) out.inverse = pluss::codem::factory::empty({0}, ScalarType::Int64, where);
    if (need_counts) out.counts = pluss::codem::factory::empty({0}, ScalarType::Int64, where);
    return out;
  }

  const std::int64_t width = x.numel() / rows;
  Series keys = x.reshape({rows, width});
  if (x.dtype().is_complex()) {
    keys = pluss::series::unite({keys.real().contiguous(), keys.imag().contiguous()}, 1);
  } else if (x.scalar_type() == ScalarType::Bool) {
    keys = keys.to(ScalarType::UInt8);
  }
  keys = keys.contiguous();

  const Series order = lexicographic_order_(keys);
  const Series starts = starts_of_runs_(keys.index_select(0, order).contiguous());
  const Series group = starts.cumsum(0).sub(scalar_like_(starts, 1.0)).contiguous();  // of each sorted row
  const std::int64_t groups = [&] {
    const ::pluss::detail::ResultRead size;  // how many distinct rows there are, which shapes the results
    return starts.sum().item<std::int64_t>();
  }();
  // Stable sorts keep equal rows in their original order, so a run starts at the earliest row of its group.
  Series first = order.index_select(0, index_of(nonzero(starts).reshape({groups}))).contiguous();
  Series counts = bincount(group, groups).to(ScalarType::Int64).contiguous();
  Series rank;  // the output position of each sorted-order group, when the order of first appearance is wanted
  if (!sorted) {
    const Series appearance = first.argsort(0, false, true).contiguous();
    first = first.index_select(0, appearance).contiguous();
    counts = counts.index_select(0, appearance).contiguous();
    rank = appearance.argsort(0, false, true).contiguous();
  }
  out.values = back(x.index_select(0, first).contiguous());
  if (need_counts) out.counts = counts;
  if (need_inverse) {
    const Series ids = sorted ? group : rank.index_select(0, group).contiguous();
    // order is a permutation, so sorting it gives the place of every original row
    out.inverse = ids.index_select(0, order.argsort(0, false, true)).contiguous();
  }
  return out;
}

UniqueDimResult_ unique_dim_impl_(const Series& a,
                                  std::int64_t dim,
                                  bool sorted,
                                  bool need_inverse,
                                  bool need_counts) {
  if (a.platform() != Platform::CPU) return unique_dim_device_(a, dim, sorted, need_inverse, need_counts);

  const std::int64_t nd = a.dim();
  PLUSS_CHECK(nd > 0, "unique(dim): expected rank >= 1");
  if (dim < 0) dim += nd;
  PLUSS_CHECK(dim >= 0 && dim < nd, "unique(dim): dim out of range");

  Series x = a.contiguous();
  if (dim != 0) x = x.transpose(0, dim).contiguous();

  const std::int64_t rows = x.size(0);
  if (rows == 0) {
    UniqueDimResult_ out{};
    out.values = (dim == 0) ? x : x.transpose(0, dim);
    if (need_inverse) out.inverse = pluss::codem::factory::empty({0}, ScalarType::Int64, Platform::CPU);
    if (need_counts) out.counts = pluss::codem::factory::empty({0}, ScalarType::Int64, Platform::CPU);
    return out;
  }

  const std::int64_t row_elems = x.numel() / rows;
  const std::size_t row_bytes = static_cast<std::size_t>(row_elems) * x.itemsize();
  const auto* raw = reinterpret_cast<const std::uint8_t*>(x.raw_data());
  const auto row_ptr = [&](std::int64_t i) -> const std::uint8_t* {
    return raw + static_cast<std::size_t>(i) * row_bytes;
  };
  const auto hash_row_bytes = [&](std::int64_t i) -> std::uint64_t {
    return hash_row_bytes_fast_(row_ptr(i), row_bytes);
  };
  const auto eq_row_bytes = [&](std::int64_t i, std::int64_t j) -> bool {
    return std::memcmp(row_ptr(i), row_ptr(j), row_bytes) == 0;
  };
  const auto less_row_bytes = [&](std::int64_t i, std::int64_t j) -> bool {
    return std::memcmp(row_ptr(i), row_ptr(j), row_bytes) < 0;
  };

  std::vector<std::int64_t> keep{};
  keep.reserve(static_cast<std::size_t>(rows));
  std::vector<std::int64_t> inverse{};
  if (need_inverse) inverse.resize(static_cast<std::size_t>(rows), 0);
  std::vector<std::int64_t> counts{};
  if (need_counts) counts.reserve(static_cast<std::size_t>(rows));

  auto dedup_with = [&](auto&& hash_row, auto&& eq_row) {
    std::unordered_map<std::uint64_t, std::vector<std::pair<std::int64_t, std::int64_t>>> buckets;
    buckets.reserve(static_cast<std::size_t>(rows * 2));

    for (std::int64_t i = 0; i < rows; ++i) {
      const std::uint64_t h = hash_row(i);
      auto& chain = buckets[h];
      std::int64_t out_idx = -1;
      for (const auto& rep : chain) {
        if (eq_row(i, rep.first)) {
          out_idx = rep.second;
          break;
        }
      }
      if (out_idx < 0) {
        out_idx = static_cast<std::int64_t>(keep.size());
        chain.push_back({i, out_idx});
        keep.push_back(i);
        if (need_counts) counts.push_back(0);
      }
      if (need_inverse) inverse[static_cast<std::size_t>(i)] = out_idx;
      if (need_counts) counts[static_cast<std::size_t>(out_idx)] += 1;
    }
  };

  auto sort_and_remap = [&](auto&& less_row) {
    if (!sorted) return;
    std::vector<std::int64_t> perm(keep.size());
    for (std::size_t i = 0; i < perm.size(); ++i) perm[i] = static_cast<std::int64_t>(i);
    std::sort(perm.begin(), perm.end(), [&](std::int64_t aidx, std::int64_t bidx) {
      return less_row(keep[static_cast<std::size_t>(aidx)], keep[static_cast<std::size_t>(bidx)]);
    });

    std::vector<std::int64_t> keep_sorted(keep.size());
    std::vector<std::int64_t> old_to_new(keep.size());
    for (std::size_t ni = 0; ni < perm.size(); ++ni) {
      const auto oi = static_cast<std::size_t>(perm[ni]);
      keep_sorted[ni] = keep[oi];
      old_to_new[oi] = static_cast<std::int64_t>(ni);
    }
    keep.swap(keep_sorted);

    if (need_counts) {
      std::vector<std::int64_t> counts_sorted(counts.size());
      for (std::size_t ni = 0; ni < perm.size(); ++ni) {
        counts_sorted[ni] = counts[static_cast<std::size_t>(perm[ni])];
      }
      counts.swap(counts_sorted);
    }
    if (need_inverse) {
      for (auto& v : inverse) v = old_to_new[static_cast<std::size_t>(v)];
    }
  };

  if (x.scalar_type() == ScalarType::Float32) {
    const auto* p = reinterpret_cast<const float*>(x.raw_data());
    const auto rowf = [&](std::int64_t i) -> const float* { return p + i * row_elems; };
    const auto hash_row = [&](std::int64_t i) -> std::uint64_t {
      const float* r = rowf(i);
      std::uint64_t h = 0xcbf29ce484222325ULL;
      for (std::int64_t k = 0; k < row_elems; ++k) {
        h ^= unique_mix64_(canonical_f32_bits_(r[k]));
        h *= 0x100000001b3ULL;
      }
      return h;
    };
    const auto eq_row = [&](std::int64_t i, std::int64_t j) -> bool {
      const float* ri = rowf(i);
      const float* rj = rowf(j);
      for (std::int64_t k = 0; k < row_elems; ++k) {
        const float u = ri[k];
        const float v = rj[k];
        if (std::isnan(u) && std::isnan(v)) continue;
        if (u != v) return false;
      }
      return true;
    };
    const auto less_row = [&](std::int64_t i, std::int64_t j) -> bool {
      const float* ri = rowf(i);
      const float* rj = rowf(j);
      for (std::int64_t k = 0; k < row_elems; ++k) {
        const float u = ri[k];
        const float v = rj[k];
        const bool un = std::isnan(u);
        const bool vn = std::isnan(v);
        if (un && vn) continue;
        if (un) return false;
        if (vn) return true;
        if (u < v) return true;
        if (u > v) return false;
      }
      return false;
    };
    dedup_with(hash_row, eq_row);
    sort_and_remap(less_row);
  } else if (x.scalar_type() == ScalarType::Float64) {
    const auto* p = reinterpret_cast<const double*>(x.raw_data());
    const auto rowf = [&](std::int64_t i) -> const double* { return p + i * row_elems; };
    const auto hash_row = [&](std::int64_t i) -> std::uint64_t {
      const double* r = rowf(i);
      std::uint64_t h = 0xcbf29ce484222325ULL;
      for (std::int64_t k = 0; k < row_elems; ++k) {
        h ^= unique_mix64_(canonical_f64_bits_(r[k]));
        h *= 0x100000001b3ULL;
      }
      return h;
    };
    const auto eq_row = [&](std::int64_t i, std::int64_t j) -> bool {
      const double* ri = rowf(i);
      const double* rj = rowf(j);
      for (std::int64_t k = 0; k < row_elems; ++k) {
        const double u = ri[k];
        const double v = rj[k];
        if (std::isnan(u) && std::isnan(v)) continue;
        if (u != v) return false;
      }
      return true;
    };
    const auto less_row = [&](std::int64_t i, std::int64_t j) -> bool {
      const double* ri = rowf(i);
      const double* rj = rowf(j);
      for (std::int64_t k = 0; k < row_elems; ++k) {
        const double u = ri[k];
        const double v = rj[k];
        const bool un = std::isnan(u);
        const bool vn = std::isnan(v);
        if (un && vn) continue;
        if (un) return false;
        if (vn) return true;
        if (u < v) return true;
        if (u > v) return false;
      }
      return false;
    };
    dedup_with(hash_row, eq_row);
    sort_and_remap(less_row);
  } else {
    dedup_with(hash_row_bytes, eq_row_bytes);
    sort_and_remap(less_row_bytes);
  }

  const std::array<std::int64_t, 1> is{{static_cast<std::int64_t>(keep.size())}};
  Series idx = pluss::codem::factory::empty(std::span<const std::int64_t>(is.data(), is.size()), ScalarType::Int64, Platform::CPU);
  auto* ip = reinterpret_cast<std::int64_t*>(idx.raw_mutable_data());
  for (std::size_t i = 0; i < keep.size(); ++i) ip[i] = keep[i];

  UniqueDimResult_ out{};
  out.values = x.index_select(0, idx);
  if (dim != 0) out.values = out.values.transpose(0, dim);

  if (need_inverse) {
    const std::array<std::int64_t, 1> inv_shape{{rows}};
    out.inverse = pluss::codem::factory::empty(std::span<const std::int64_t>(inv_shape.data(), inv_shape.size()), ScalarType::Int64, Platform::CPU);
    auto* op = reinterpret_cast<std::int64_t*>(out.inverse.raw_mutable_data());
    for (std::size_t i = 0; i < inverse.size(); ++i) op[i] = inverse[i];
  }
  if (need_counts) {
    const std::array<std::int64_t, 1> cnt_shape{{static_cast<std::int64_t>(counts.size())}};
    out.counts = pluss::codem::factory::empty(std::span<const std::int64_t>(cnt_shape.data(), cnt_shape.size()), ScalarType::Int64, Platform::CPU);
    auto* op = reinterpret_cast<std::int64_t*>(out.counts.raw_mutable_data());
    for (std::size_t i = 0; i < counts.size(); ++i) op[i] = counts[i];
  }
  return out;
}

} // namespace

Series unique(const Series& a, std::int64_t dim, bool sorted) {
  return unique_dim_impl_(a, dim, sorted, false, false).values;
}

std::vector<Series> unique(const Series& a,
                           std::int64_t dim,
                           bool sorted,
                           bool return_inverse,
                           bool return_counts) {
  UniqueDimResult_ r = unique_dim_impl_(a, dim, sorted, return_inverse, return_counts);
  if (return_inverse && return_counts) return {r.values, r.inverse, r.counts};
  if (return_inverse) return {r.values, r.inverse};
  if (return_counts) return {r.values, r.counts};
  return {r.values};
}

namespace {

Series set_flatten_1d_(const Series& x) {
  return (x.dim() == 1) ? x.contiguous() : x.reshape({x.numel()}).contiguous();
}

template <class T>
Series membership_mask_1d_cpu_hash_(const Series& lhs, const Series& rhs) {
  Series out = pluss::codem::factory::empty(lhs.sizes(), ScalarType::Bool, Platform::CPU);
  const T* lp = reinterpret_cast<const T*>(lhs.raw_data());
  const T* rp = reinterpret_cast<const T*>(rhs.raw_data());
  bool* op = reinterpret_cast<bool*>(out.raw_mutable_data());

  std::unordered_set<T> lookup;
  const std::int64_t rhs_n = rhs.numel();
  if (rhs_n > 0) {
    lookup.reserve(static_cast<std::size_t>(rhs_n * 2 + 1));
  }
  for (std::int64_t i = 0; i < rhs_n; ++i) {
    const T v = rp[i];
    if constexpr (std::is_floating_point_v<T>) {
      if (std::isnan(v)) continue;
    }
    lookup.insert(v);
  }

  const std::int64_t lhs_n = lhs.numel();
  for (std::int64_t i = 0; i < lhs_n; ++i) {
    const T v = lp[i];
    if constexpr (std::is_floating_point_v<T>) {
      if (std::isnan(v)) {
        op[i] = false;
        continue;
      }
    }
    op[i] = lookup.find(v) != lookup.end();
  }
  return out;
}

Series membership_mask_1d_(const Series& lhs, const Series& rhs) {
  if (lhs.numel() == 0 || rhs.numel() == 0) {
    return pluss::codem::factory::zeros(lhs.sizes(), ScalarType::Bool).to(lhs.platform());
  }
  if (lhs.platform() == Platform::CPU &&
      rhs.platform() == Platform::CPU &&
      lhs.scalar_type() == rhs.scalar_type()) {
    const Series lc = lhs.contiguous();
    const Series rc = rhs.contiguous();
    switch (lc.scalar_type()) {
      case ScalarType::Bool: return membership_mask_1d_cpu_hash_<bool>(lc, rc);
      case ScalarType::Int8: return membership_mask_1d_cpu_hash_<std::int8_t>(lc, rc);
      case ScalarType::UInt8: return membership_mask_1d_cpu_hash_<std::uint8_t>(lc, rc);
      case ScalarType::Int16: return membership_mask_1d_cpu_hash_<std::int16_t>(lc, rc);
      case ScalarType::UInt16: return membership_mask_1d_cpu_hash_<std::uint16_t>(lc, rc);
      case ScalarType::Int32: return membership_mask_1d_cpu_hash_<std::int32_t>(lc, rc);
      case ScalarType::UInt32: return membership_mask_1d_cpu_hash_<std::uint32_t>(lc, rc);
      case ScalarType::Int64: return membership_mask_1d_cpu_hash_<std::int64_t>(lc, rc);
      case ScalarType::Float32: return membership_mask_1d_cpu_hash_<float>(lc, rc);
      case ScalarType::Float64: return membership_mask_1d_cpu_hash_<double>(lc, rc);
      default: break;
    }
  }
  return lhs.unsqueeze(1).eq(rhs.unsqueeze(0)).any(/*dim=*/1, /*keepdim=*/false);
}

Series unique_for_set_1d_(const Series& x, bool assume_unique) {
  if (assume_unique) return set_flatten_1d_(x);
  return unique(set_flatten_1d_(x), /*sorted=*/false);
}

std::int64_t normalize_set_dim_(const Series& x, std::int64_t dim, std::string_view op) {
  const std::int64_t nd = x.dim();
  PLUSS_CHECK(nd > 0, std::string(op) + ": expected rank >= 1");
  if (dim < 0) dim += nd;
  PLUSS_CHECK(dim >= 0 && dim < nd, std::string(op) + ": dim out of range");
  return dim;
}

std::int64_t require_set_along_compatible_(
    const Series& a,
    const Series& b,
    std::int64_t dim,
    std::string_view op) {
  require_same_platform(a, b, op);
  PLUSS_CHECK(a.scalar_type() == b.scalar_type(), std::string(op) + ": input dtypes must match");
  PLUSS_CHECK(a.dim() == b.dim(), std::string(op) + ": ranks must match");
  const std::int64_t dim_norm = normalize_set_dim_(a, dim, op);
  for (std::int64_t d = 0; d < a.dim(); ++d) {
    if (d == dim_norm) continue;
    PLUSS_CHECK(
        a.size(d) == b.size(d),
        std::string(op) + ": non-target dimensions must match");
  }
  return dim_norm;
}

Series transpose_dim_front_(const Series& x, std::int64_t dim) {
  return (dim == 0) ? x.contiguous() : x.transpose(0, dim).contiguous();
}

Series flatten_front_slices_(const Series& x_front) {
  const std::int64_t rows = x_front.size(0);
  const std::int64_t cols = (rows == 0) ? 0 : (x_front.numel() / rows);
  return x_front.reshape({rows, cols}).contiguous();
}

Series empty_front_like_with_rows_(const Series& ref_front, std::int64_t rows) {
  std::vector<std::int64_t> out_sizes(ref_front.sizes().begin(), ref_front.sizes().end());
  out_sizes[0] = rows;
  return pluss::codem::factory::empty(out_sizes, ref_front.scalar_type(), ref_front.platform());
}

Series restore_front_layout_(const Series& x_front, std::int64_t dim) {
  return (dim == 0) ? x_front : x_front.transpose(0, dim).contiguous();
}

bool number_theory_dtype_supported_(ScalarType dt) {
  switch (dt) {
    case ScalarType::Bool:
    case ScalarType::Int8:
    case ScalarType::Int16:
    case ScalarType::Int32:
    case ScalarType::Int64:
    case ScalarType::UInt8:
    case ScalarType::UInt16:
    case ScalarType::UInt32:
      return true;
    default:
      return false;
  }
}

bool is_prime_i64_(std::int64_t n) {
  if (n <= 1) return false;
  if (n <= 3) return true;
  if ((n % 2) == 0 || (n % 3) == 0) return false;
  for (std::int64_t d = 5; d <= (n / d); d += 6) {
    if ((n % d) == 0 || (n % (d + 2)) == 0) return false;
  }
  return true;
}

std::vector<std::uint8_t> prime_sieve_upto_(std::int64_t max_n) {
  PLUSS_CHECK(max_n >= 0, "internal: sieve max_n must be >= 0");
  std::vector<std::uint8_t> sieve(static_cast<std::size_t>(max_n + 1), static_cast<std::uint8_t>(1));
  if (max_n >= 0) sieve[0] = 0;
  if (max_n >= 1) sieve[1] = 0;
  for (std::int64_t p = 2; p <= (max_n / p); ++p) {
    if (!sieve[static_cast<std::size_t>(p)]) continue;
    for (std::int64_t m = p * p; m <= max_n; m += p) {
      sieve[static_cast<std::size_t>(m)] = 0;
    }
  }
  return sieve;
}

const std::vector<std::int64_t>& nth_prime_table_upto_(std::int64_t n_max) {
  static thread_local std::vector<std::int64_t> cache;
  if (static_cast<std::int64_t>(cache.size()) >= n_max) {
    return cache;
  }

  auto upper_bound_nth_prime = [](std::int64_t n) -> std::int64_t {
    if (n < 6) return 15;
    const double nd = static_cast<double>(n);
    const double ub = nd * (std::log(nd) + std::log(std::log(nd)));
    return static_cast<std::int64_t>(std::ceil(ub + 16.0));
  };

  std::int64_t upper = upper_bound_nth_prime(n_max);
  while (true) {
    const auto sieve = prime_sieve_upto_(upper);
    std::vector<std::int64_t> primes;
    primes.reserve(static_cast<std::size_t>(n_max));
    for (std::int64_t v = 2; v <= upper; ++v) {
      if (!sieve[static_cast<std::size_t>(v)]) continue;
      primes.push_back(v);
      if (static_cast<std::int64_t>(primes.size()) == n_max) break;
    }
    if (static_cast<std::int64_t>(primes.size()) >= n_max) {
      cache = std::move(primes);
      return cache;
    }
    upper = upper + (upper / 2) + 64;
  }
}

std::int64_t least_prime_factor_i64_(std::int64_t n) {
  if (n == 0) return 0;
  if (n == 1 || n == -1) return 1;
  PLUSS_CHECK(n != std::numeric_limits<std::int64_t>::min(), "factor: value too small to factor safely");
  std::int64_t x = n < 0 ? -n : n;
  if ((x % 2) == 0) return 2;
  if ((x % 3) == 0) return 3;
  for (std::int64_t d = 5; d <= (x / d); d += 6) {
    if ((x % d) == 0) return d;
    const std::int64_t d2 = d + 2;
    if ((x % d2) == 0) return d2;
  }
  return x;
}

Series as_i64_cpu_for_number_theory_(const Series& input, std::string_view op) {
  PLUSS_CHECK(number_theory_dtype_supported_(input.scalar_type()),
              std::string(op) + ": expects integral/bool dtype (UInt64 currently unsupported)");
  Series src = input.contiguous();
  if (src.scalar_type() != ScalarType::Int64) {
    src = src.to(ScalarType::Int64);
  }
  return src;
}

// IsPrime or LeastFactor of an Int64 Series, computed on the GPU that holds it.
Series number_theory_on_gpu_(native::Integer op, const Series& input, std::string_view name) {
  PLUSS_CHECK(number_theory_dtype_supported_(input.scalar_type()),
              std::string(name) + ": expects integral/bool dtype (UInt64 currently unsupported)");
  const Series x = input.to(ScalarType::Int64).contiguous();
  Series out = pluss::codem::factory::empty(x.sizes(), ScalarType::Int64, x.platform());
  const bool ran = x.platform() == Platform::CUDA ? native::cuda::run_integer(op, x, x, out)
                                                   : native::mps::run_integer(op, x, x, out);
  PLUSS_CHECK(ran, std::string(name) + ": the GPU kernel refused the operands");
  return out;
}

Series is_prime_series_fast_(const Series& input) {
  if (input.platform() != Platform::CPU) {
    return number_theory_on_gpu_(native::Integer::IsPrime, input, "is_prime").to(ScalarType::Bool);
  }
  const Series src = as_i64_cpu_for_number_theory_(input, "is_prime");
  Series out = pluss::codem::factory::empty(src.sizes(), ScalarType::Bool, Platform::CPU);

  const std::int64_t* ip = reinterpret_cast<const std::int64_t*>(src.raw_data());
  bool* optr = reinterpret_cast<bool*>(out.raw_mutable_data());
  const std::int64_t n = src.numel();
  std::int64_t max_pos = 1;
  for (std::int64_t i = 0; i < n; ++i) {
    if (ip[i] > max_pos) max_pos = ip[i];
  }

  constexpr std::int64_t kSieveLimit = 5000000;
  const bool use_sieve = (max_pos >= 2 && max_pos <= kSieveLimit);
  std::vector<std::uint8_t> sieve;
  if (use_sieve) {
    sieve = prime_sieve_upto_(max_pos);
  }
  std::unordered_map<std::int64_t, bool> cache;
  cache.reserve(static_cast<std::size_t>(std::min<std::int64_t>(n, 1024)));

  for (std::int64_t i = 0; i < n; ++i) {
    const std::int64_t v = ip[i];
    if (v < 2) {
      optr[i] = false;
      continue;
    }
    if (use_sieve && v <= max_pos) {
      optr[i] = sieve[static_cast<std::size_t>(v)] != 0;
      continue;
    }
    const auto it = cache.find(v);
    if (it != cache.end()) {
      optr[i] = it->second;
      continue;
    }
    const bool is_p = is_prime_i64_(v);
    cache.emplace(v, is_p);
    optr[i] = is_p;
  }

  if (input.platform() != Platform::CPU) {
    out = out.to(input.platform());
  }
  return out;
}

Series nth_prime_series_fast_(const Series& input) {
  if (input.platform() != Platform::CPU) {
    // The primes up to a bound past the largest index asked for are picked out on the device.
    PLUSS_CHECK(number_theory_dtype_supported_(input.scalar_type()),
                "prime: expects integral/bool dtype (UInt64 currently unsupported)");
    const Series n = input.to(ScalarType::Int64).contiguous();
    if (n.numel() == 0) return n;
    std::int64_t low = 0, high = 0;
    {
      const ::pluss::detail::ResultRead checking;  // the range of the indices, which sizes the table
      low = n.min().item<std::int64_t>();
      high = n.max().item<std::int64_t>();
    }
    PLUSS_CHECK(low >= 1, "prime: expects n >= 1");
    PLUSS_CHECK(high <= 200000, "prime: n too large for direct nth-prime routine");
    const double top = static_cast<double>(high);
    const auto bound = high < 6 ? std::int64_t{15}
                                : static_cast<std::int64_t>(std::ceil(top * (std::log(top) + std::log(std::log(top))) + 16.0));
    const Series every = pluss::codem::factory::arange(0, static_cast<double>(bound + 1), 1, ScalarType::Int64, n.platform());
    const Series prime = number_theory_on_gpu_(native::Integer::IsPrime, every, "prime");
    const Series table = every.index_select(0, nonzero(prime).reshape({-1})).contiguous();
    const Series at = n.reshape({n.numel()}).sub(pluss::series::full_like(n.reshape({n.numel()}), 1.0, ScalarType::Int64));
    return table.index_select(0, at.contiguous()).reshape(n.sizes());
  }
  const Series src = as_i64_cpu_for_number_theory_(input, "prime");
  const std::int64_t* ip = reinterpret_cast<const std::int64_t*>(src.raw_data());
  const std::int64_t n = src.numel();

  std::int64_t max_n = 1;
  for (std::int64_t i = 0; i < n; ++i) {
    const std::int64_t v = ip[i];
    PLUSS_CHECK(v >= 1, "prime: expects n >= 1");
    PLUSS_CHECK(v <= 200000, "prime: n too large for direct nth-prime routine");
    if (v > max_n) max_n = v;
  }
  const auto& table = nth_prime_table_upto_(max_n);

  Series out = pluss::codem::factory::empty(src.sizes(), ScalarType::Int64, Platform::CPU);
  std::int64_t* optr = reinterpret_cast<std::int64_t*>(out.raw_mutable_data());
  for (std::int64_t i = 0; i < n; ++i) {
    optr[i] = table[static_cast<std::size_t>(ip[i] - 1)];
  }
  if (input.platform() != Platform::CPU) {
    out = out.to(input.platform());
  }
  return out;
}

Series least_prime_factor_series_fast_(const Series& input) {
  if (input.platform() != Platform::CPU) {
    if (input.numel() > 0) {
      const ::pluss::detail::ResultRead checking;  // the smallest value, which has no magnitude in int64
      PLUSS_CHECK(input.to(ScalarType::Int64).min().item<std::int64_t>() != std::numeric_limits<std::int64_t>::min(),
                  "factor: value too small to factor safely");
    }
    return number_theory_on_gpu_(native::Integer::LeastFactor, input, "factor");
  }
  const Series src = as_i64_cpu_for_number_theory_(input, "factor");
  const std::int64_t* ip = reinterpret_cast<const std::int64_t*>(src.raw_data());
  const std::int64_t n = src.numel();

  std::int64_t max_abs = 0;
  for (std::int64_t i = 0; i < n; ++i) {
    const std::int64_t v = ip[i];
    PLUSS_CHECK(v != std::numeric_limits<std::int64_t>::min(), "factor: value too small to factor safely");
    const std::int64_t av = (v < 0) ? -v : v;
    if (av > max_abs) max_abs = av;
  }

  Series out = pluss::codem::factory::empty(src.sizes(), ScalarType::Int64, Platform::CPU);
  std::int64_t* optr = reinterpret_cast<std::int64_t*>(out.raw_mutable_data());

  constexpr std::int64_t kSpfLimit = 5000000;
  if (max_abs <= kSpfLimit) {
    std::vector<std::int32_t> spf(static_cast<std::size_t>(max_abs + 1), 0);
    for (std::int64_t i = 2; i <= max_abs; ++i) {
      if (spf[static_cast<std::size_t>(i)] != 0) continue;
      spf[static_cast<std::size_t>(i)] = static_cast<std::int32_t>(i);
      if (i > (max_abs / i)) continue;
      for (std::int64_t j = i * i; j <= max_abs; j += i) {
        if (spf[static_cast<std::size_t>(j)] == 0) {
          spf[static_cast<std::size_t>(j)] = static_cast<std::int32_t>(i);
        }
      }
    }
    for (std::int64_t i = 0; i < n; ++i) {
      const std::int64_t v = ip[i];
      if (v == 0) {
        optr[i] = 0;
        continue;
      }
      if (v == 1 || v == -1) {
        optr[i] = 1;
        continue;
      }
      const std::int64_t x = (v < 0) ? -v : v;
      const std::int32_t f = spf[static_cast<std::size_t>(x)];
      optr[i] = (f == 0) ? x : static_cast<std::int64_t>(f);
    }
  } else {
    std::unordered_map<std::int64_t, std::int64_t> cache;
    cache.reserve(static_cast<std::size_t>(std::min<std::int64_t>(n, 1024)));
    for (std::int64_t i = 0; i < n; ++i) {
      const std::int64_t v = ip[i];
      const auto it = cache.find(v);
      if (it != cache.end()) {
        optr[i] = it->second;
        continue;
      }
      const std::int64_t f = least_prime_factor_i64_(v);
      cache.emplace(v, f);
      optr[i] = f;
    }
  }

  if (input.platform() != Platform::CPU) {
    out = out.to(input.platform());
  }
  return out;
}

Series cartprod_pair_1d_(const Series& lhs_raw, const Series& rhs_raw) {
  require_same_platform(lhs_raw, rhs_raw, "cartprod");
  PLUSS_CHECK(lhs_raw.scalar_type() == rhs_raw.scalar_type(), "cartprod: input dtypes must match");
  const Series lhs = set_flatten_1d_(lhs_raw);
  const Series rhs = set_flatten_1d_(rhs_raw);
  const std::int64_t n = lhs.numel();
  const std::int64_t m = rhs.numel();
  if (n == 0 || m == 0) {
    return pluss::codem::factory::empty(std::vector<std::int64_t>{0, 2}, lhs.scalar_type(), lhs.platform());
  }
  const Series left = lhs.repeat_interleave(m, /*dim=*/0).reshape({n * m, 1});
  const Series right = rhs.repeat(std::vector<std::int64_t>{n}).reshape({n * m, 1});
  return pluss::series::unite({left, right}, /*dim=*/1, /*strict_dtype=*/true);
}

} // namespace

Series isin(const Series& elements, const Series& test_elements) {
  return isin(elements, test_elements, /*assume_unique=*/false, /*invert=*/false);
}

Series isin(const Series& elements, const Series& test_elements, bool assume_unique) {
  return isin(elements, test_elements, assume_unique, /*invert=*/false);
}

Series isin(const Series& elements,
            const Series& test_elements,
            bool assume_unique,
            bool invert) {
  require_same_platform(elements, test_elements, "isin");
  PLUSS_CHECK(
      elements.scalar_type() == test_elements.scalar_type(),
      "isin: elements and test_elements must have the same dtype");

  const Series elems = set_flatten_1d_(elements);
  Series tests = set_flatten_1d_(test_elements);
  if (!assume_unique) {
    tests = unique(tests, /*sorted=*/false);
  }

  Series mask = membership_mask_1d_(elems, tests);
  if (invert) {
    mask = mask.logical_not();
  }
  if (elements.dim() == 1) {
    return mask;
  }
  return mask.reshape(elements.sizes());
}

Series union1d(const Series& a, const Series& b) {
  return union1d(a, b, /*sorted=*/true);
}

Series union1d(const Series& a, const Series& b, bool sorted) {
  require_same_platform(a, b, "union1d");
  PLUSS_CHECK(a.scalar_type() == b.scalar_type(), "union1d: input dtypes must match");

  const Series joined = pluss::series::unite(
      {set_flatten_1d_(a), set_flatten_1d_(b)},
      /*dim=*/0,
      /*strict_dtype=*/true);
  return unique(joined, sorted);
}

Series intersect1d(const Series& a, const Series& b) {
  return intersect1d(a, b, /*sorted=*/true, /*assume_unique=*/false);
}

Series intersect1d(const Series& a, const Series& b, bool sorted) {
  return intersect1d(a, b, sorted, /*assume_unique=*/false);
}

Series intersect1d(const Series& a,
                   const Series& b,
                   bool sorted,
                   bool assume_unique) {
  require_same_platform(a, b, "intersect1d");
  PLUSS_CHECK(a.scalar_type() == b.scalar_type(), "intersect1d: input dtypes must match");

  const Series ua = unique_for_set_1d_(a, assume_unique);
  const Series ub = unique_for_set_1d_(b, assume_unique);
  const Series mask = membership_mask_1d_(ua, ub);
  Series out = ua.masked_select(mask);
  if (sorted) {
    return unique(out, /*sorted=*/true);
  }
  return out;
}

Series setdiff1d(const Series& a, const Series& b) {
  return setdiff1d(a, b, /*sorted=*/true, /*assume_unique=*/false);
}

Series setdiff1d(const Series& a, const Series& b, bool sorted) {
  return setdiff1d(a, b, sorted, /*assume_unique=*/false);
}

Series setdiff1d(const Series& a,
                 const Series& b,
                 bool sorted,
                 bool assume_unique) {
  require_same_platform(a, b, "setdiff1d");
  PLUSS_CHECK(a.scalar_type() == b.scalar_type(), "setdiff1d: input dtypes must match");

  const Series ua = unique_for_set_1d_(a, assume_unique);
  const Series ub = unique_for_set_1d_(b, assume_unique);
  const Series mask = membership_mask_1d_(ua, ub).logical_not();
  Series out = ua.masked_select(mask);
  if (sorted) {
    return unique(out, /*sorted=*/true);
  }
  return out;
}

Series setxor1d(const Series& a, const Series& b) {
  return setxor1d(a, b, /*sorted=*/true, /*assume_unique=*/false);
}

Series setxor1d(const Series& a, const Series& b, bool sorted) {
  return setxor1d(a, b, sorted, /*assume_unique=*/false);
}

Series setxor1d(const Series& a,
                const Series& b,
                bool sorted,
                bool assume_unique) {
  require_same_platform(a, b, "setxor1d");
  PLUSS_CHECK(a.scalar_type() == b.scalar_type(), "setxor1d: input dtypes must match");

  const Series ua = unique_for_set_1d_(a, assume_unique);
  const Series ub = unique_for_set_1d_(b, assume_unique);
  const Series only_a = setdiff1d(ua, ub, /*sorted=*/false, /*assume_unique=*/true);
  const Series only_b = setdiff1d(ub, ua, /*sorted=*/false, /*assume_unique=*/true);
  Series out = pluss::series::unite({only_a, only_b}, /*dim=*/0, /*strict_dtype=*/true);
  if (sorted) {
    return unique(out, /*sorted=*/true);
  }
  return out;
}

Series set_unionize(const Series& a,
                    pluss::msharp::RangeView::Of<Series> others,
                    bool sorted) {
  if (others.empty()) {
    return unique(set_flatten_1d_(a), sorted);
  }
  if (others.size() == 1) {
    return union1d(a, *others.begin(), sorted);
  }

  Series out = set_flatten_1d_(a);
  for (const Series& other : others) {
    out = union1d(out, other, /*sorted=*/false);
  }
  if (sorted) {
    return unique(out, /*sorted=*/true);
  }
  return out;
}

Series set_intersection(const Series& a,
                        pluss::msharp::RangeView::Of<Series> others,
                        bool sorted,
                        bool assume_unique) {
  if (others.empty()) {
    return unique(unique_for_set_1d_(a, assume_unique), sorted);
  }
  if (others.size() == 1) {
    return intersect1d(a, *others.begin(), sorted, assume_unique);
  }

  Series out = unique_for_set_1d_(a, assume_unique);
  for (const Series& other : others) {
    const Series rhs = unique_for_set_1d_(other, assume_unique);
    out = intersect1d(out, rhs, /*sorted=*/false, /*assume_unique=*/true);
    if (out.numel() == 0) {
      break;
    }
  }
  if (sorted) {
    return unique(out, /*sorted=*/true);
  }
  return out;
}

Series unionize_along(const Series& a,
                      const Series& b,
                      std::int64_t dim,
                      bool sorted) {
  const std::int64_t dim_norm = require_set_along_compatible_(a, b, dim, "unionize_along");
  const Series joined = pluss::series::unite({a, b}, dim_norm, /*strict_dtype=*/true);
  return unique(joined, dim_norm, sorted);
}

Series intersection_along(const Series& a,
                          const Series& b,
                          std::int64_t dim,
                          bool sorted,
                          bool assume_unique) {
  const std::int64_t dim_norm = require_set_along_compatible_(a, b, dim, "intersection_along");
  const Series a_front = transpose_dim_front_(a, dim_norm);
  const Series b_front = transpose_dim_front_(b, dim_norm);
  const Series ua = assume_unique ? a_front : unique(a_front, /*dim=*/0, /*sorted=*/false);
  const Series ub = assume_unique ? b_front : unique(b_front, /*dim=*/0, /*sorted=*/false);

  Series out_front = empty_front_like_with_rows_(ua, 0);
  if (ua.size(0) != 0 && ub.size(0) != 0) {
    const Series ua_rows = flatten_front_slices_(ua);
    const Series ub_rows = flatten_front_slices_(ub);
    const Series mask = ua_rows.unsqueeze(1).eq(ub_rows.unsqueeze(0)).all(/*dim=*/2, /*keepdim=*/false).any(/*dim=*/1, /*keepdim=*/false);
    const Series idx2d = nonzero(mask);
    if (idx2d.numel() > 0) {
      const Series idx = idx2d.squeeze(-1);
      out_front = ua.index_select(0, idx);
    }
  }

  if (sorted) {
    out_front = unique(out_front, /*dim=*/0, /*sorted=*/true);
  }
  return restore_front_layout_(out_front, dim_norm);
}

Series setdiff_along(const Series& a,
                     const Series& b,
                     std::int64_t dim,
                     bool sorted,
                     bool assume_unique) {
  const std::int64_t dim_norm = require_set_along_compatible_(a, b, dim, "setdiff_along");
  const Series a_front = transpose_dim_front_(a, dim_norm);
  const Series b_front = transpose_dim_front_(b, dim_norm);
  const Series ua = assume_unique ? a_front : unique(a_front, /*dim=*/0, /*sorted=*/false);
  const Series ub = assume_unique ? b_front : unique(b_front, /*dim=*/0, /*sorted=*/false);

  Series out_front = empty_front_like_with_rows_(ua, 0);
  if (ua.size(0) != 0) {
    Series keep_mask = pluss::codem::factory::ones({ua.size(0)}, ScalarType::Bool).to(ua.platform());
    if (ub.size(0) != 0) {
      const Series ua_rows = flatten_front_slices_(ua);
      const Series ub_rows = flatten_front_slices_(ub);
      keep_mask =
          ua_rows.unsqueeze(1)
              .eq(ub_rows.unsqueeze(0))
              .all(/*dim=*/2, /*keepdim=*/false)
              .any(/*dim=*/1, /*keepdim=*/false)
              .logical_not();
    }
    const Series idx2d = nonzero(keep_mask);
    if (idx2d.numel() > 0) {
      const Series idx = idx2d.squeeze(-1);
      out_front = ua.index_select(0, idx);
    }
  }

  if (sorted) {
    out_front = unique(out_front, /*dim=*/0, /*sorted=*/true);
  }
  return restore_front_layout_(out_front, dim_norm);
}

Series setxor_along(const Series& a,
                    const Series& b,
                    std::int64_t dim,
                    bool sorted,
                    bool assume_unique) {
  const std::int64_t dim_norm = require_set_along_compatible_(a, b, dim, "setxor_along");
  const Series only_a = setdiff_along(a, b, dim_norm, /*sorted=*/false, assume_unique);
  const Series only_b = setdiff_along(b, a, dim_norm, /*sorted=*/false, assume_unique);
  return unionize_along(only_a, only_b, dim_norm, sorted);
}

Series bincount(const Series& a, std::int64_t minlength) {
  PLUSS_CHECK(minlength >= 0, "bincount: minlength must be >= 0");

  if (a.platform() != Platform::CPU) {
    // Counted by adding ones into the bins. Metal adds in float32; CUDA counts exactly.
    const ScalarType counted = a.platform() == Platform::MPS ? ScalarType::Float32 : ScalarType::Int64;
    PLUSS_CHECK(
        a.scalar_type() == ScalarType::Int64 || a.scalar_type() == ScalarType::Int32,
        "bincount: the GPU path supports int32/int64 input only");
    auto x = ((a.dim() == 1) ? a.contiguous() : a.reshape({a.numel()}).contiguous()).to(ScalarType::Int64);
    if (x.numel() == 0) {
      const auto outn = std::max<std::int64_t>(0, minlength);
      return pluss::codem::factory::zeros({outn}, ScalarType::Int64).to(a.platform());
    }

    const Series min_s = amin(x).to(Platform::CPU).contiguous();
    const Series max_s = amax(x).to(Platform::CPU).contiguous();
    PLUSS_CHECK(min_s.numel() == 1 && max_s.numel() == 1, "bincount: internal scalar extraction failure");
    const auto min_v = read_i64_element(min_s, 0);
    const auto maxv = read_i64_element(max_s, 0);
    PLUSS_CHECK(min_v >= 0, "bincount: input must be non-negative");
    const auto outn = std::max<std::int64_t>(minlength, maxv + 1);

    auto src = pluss::codem::factory::ones({x.numel()}, counted).to(a.platform());
    auto out = pluss::codem::factory::zeros({outn}, counted).to(a.platform());
    out = scatter_add(out, 0, x, src);
    return counted == ScalarType::Int64 ? out : out.round().to(ScalarType::Int64);
  }

  PLUSS_CHECK(a.scalar_type() == ScalarType::Int64 || a.scalar_type() == ScalarType::Int32 ||
              a.scalar_type() == ScalarType::Int16 || a.scalar_type() == ScalarType::Int8, "bincount: input must be integer");
  auto x = a.contiguous();
  const auto n = x.numel();
  std::int64_t maxv = -1;
  for (std::int64_t i=0;i<n;++i) {
    const auto v = read_i64_element(x, i);
    PLUSS_CHECK(v >= 0, "bincount: input must be non-negative");
    if (v > maxv) maxv = v;
  }
  const std::int64_t outn = std::max<std::int64_t>(minlength, maxv + 1);
  Series out = pluss::codem::factory::zeros({outn}, ScalarType::Int64).to(x.platform());
  auto* op = reinterpret_cast<std::int64_t*>(out.raw_mutable_data());
  for (std::int64_t i=0;i<n;++i) {
    const auto v = read_i64_element(x, i);
    ++op[v];
  }
  return out;
}

Series histc(const Series& a, std::int64_t bins, double min, double max) {
  PLUSS_CHECK(bins > 0, "histc: bins must be > 0");

  if (a.platform() != Platform::CPU) {
    const ScalarType real = a.platform() == Platform::MPS ? ScalarType::Float32 : ScalarType::Float64;
    auto x = ((a.dim() == 1) ? a.contiguous() : a.reshape({a.numel()}).contiguous()).to(real);
    const auto n = x.numel();

    if (min == 0.0 && max == 0.0) {
      // The range is that of the finite values, as on the CPU.
      const Series finite = masked_select(x, isfinite(x));
      min = finite.numel() == 0 ? 0.0 : amin(finite).to(Platform::CPU).to(ScalarType::Float64).item<double>();
      max = finite.numel() == 0 ? 0.0 : amax(finite).to(Platform::CPU).to(ScalarType::Float64).item<double>();
    }

    const auto min_s = scalar_like_(x, min);
    const auto max_s = scalar_like_(x, max);
    auto valid = isfinite(x).logical_and(ge(x, min_s)).logical_and(le(x, max_s));
    auto weights = valid.to(real);

    auto out = pluss::codem::factory::zeros({bins}, real).to(a.platform());
    if (n == 0) {
      return out.to(ScalarType::Int64);
    }

    auto idx_f = pluss::codem::factory::zeros({n}, real).to(a.platform());
    if (!(max > min) || bins == 1) {
      idx_f = pluss::codem::factory::zeros({n}, real).to(a.platform());
    } else {
      const auto scale_s = scalar_like_(x, static_cast<double>(bins) / (max - min));
      idx_f = floor(mul(sub(x, min_s), scale_s));
      const auto last_bin = scalar_like_(x, static_cast<double>(bins - 1));
      idx_f = where(eq(x, max_s), last_bin, idx_f);
      idx_f = clamp_max(clamp_min(idx_f, 0.0), static_cast<double>(bins - 1));
    }
    // A value outside the range, or NaN, adds nothing but still needs a bin to point at.
    auto idx = where(valid, idx_f, scalar_like_(idx_f, 0.0)).to(ScalarType::Int64);
    out = scatter_add(out, 0, idx, weights);
    return out.to(ScalarType::Int64);
  }

  const bool use_f32 = (a.platform() == Platform::MPS);
  auto x = a.contiguous().to(use_f32 ? ScalarType::Float32 : ScalarType::Float64);
  const auto n = x.numel();
  if (min == 0.0 && max == 0.0) {
    // infer min/max ignoring NaN/inf
    bool any = false;
    double mn=0, mx=0;
    for (std::int64_t i=0;i<n;++i) {
      const double v = use_f32
                           ? static_cast<double>(reinterpret_cast<const float*>(x.raw_data())[i])
                           : reinterpret_cast<const double*>(x.raw_data())[i];
      if (!std::isfinite(v)) continue;
      if (!any) { mn = mx = v; any=true; }
      else { mn = std::min(mn,v); mx = std::max(mx,v); }
    }
    if (!any) { mn = 0.0; mx = 0.0; }
    min = mn; max = mx;
  }
  Series out = pluss::codem::factory::zeros({bins}, ScalarType::Int64).to(x.platform());
  auto* op = reinterpret_cast<std::int64_t*>(out.raw_mutable_data());
  if (bins == 1) {
    // all finite in one bin if within [min,max]
    for (std::int64_t i=0;i<n;++i) {
      const double v = use_f32
                           ? static_cast<double>(reinterpret_cast<const float*>(x.raw_data())[i])
                           : reinterpret_cast<const double*>(x.raw_data())[i];
      if (!std::isfinite(v)) continue;
      if (v >= min && v <= max) ++op[0];
    }
    return out;
  }
  const double scale = (bins) / (max - min);
  for (std::int64_t i=0;i<n;++i) {
    const double v = use_f32
                         ? static_cast<double>(reinterpret_cast<const float*>(x.raw_data())[i])
                         : reinterpret_cast<const double*>(x.raw_data())[i];
    if (!std::isfinite(v)) continue;
    if (v < min || v > max) continue;
    std::int64_t b = (v == max) ? (bins-1) : (std::int64_t)((v - min) * scale);
    if (b < 0) b = 0;
    if (b >= bins) b = bins-1;
    ++op[b];
  }
  return out;
}

Series nonzero(const Series& a) {
  if (a.numel() == 0) {
    const std::array<std::int64_t, 2> out_shape{{0, a.dim()}};
    return pluss::codem::factory::empty(std::span<const std::int64_t>(out_shape.data(), out_shape.size()),
                         ScalarType::Int64,
                         a.platform());
  }

  // Only a rank-0 tensor has no coordinates to report: its result is (1 x 0) when it is nonzero and (0 x 0) otherwise. A one-element
  // vector still has one coordinate (its index 0), so it yields (1 x 1) holding 0 or (0 x 1), like every longer vector.
  if (a.dim() == 0 || (a.dim() == 1 && a.numel() == 1)) {
    const bool present = a.ne(0.0).to(Platform::CPU).host<bool>().array().data.at(static_cast<std::size_t>(0));
    const std::array<std::int64_t, 2> out_shape{{present ? 1 : 0, a.dim()}};
    const std::span<const std::int64_t> shape(out_shape.data(), out_shape.size());
    return a.dim() == 0 ? pluss::codem::factory::empty(shape, ScalarType::Int64, a.platform())
                        : pluss::codem::factory::zeros(shape, ScalarType::Int64, a.platform());
  }

  if (a.platform() == Platform::MPS) {
    const bool route_supported = native::mps::supports_nonzero(ScalarType::Bool);
    if (!route_supported) {
      require_mps_native_dispatch_supported_("nonzero");
    }
    if (route_supported) {
      const Series mask = a.ne(0.0).contiguous();
      return native::mps::nonzero(mask);
    }
    const Series cpu = a.to(Platform::CPU);
    return nonzero(cpu).to(Platform::MPS);
  }
  if (a.platform() == Platform::CUDA) {
    const bool native_enabled = native::cuda::native_indexing_enabled();
    const bool native_strict = native::cuda::native_indexing_strict();
    const bool route_supported = native::cuda::supports_nonzero(a);
    return cuda_device_or_bridge_(
        "nonzero",
        [&]() -> Series {
          return native::cuda::run_nonzero(a);
        },
        [&]() {
          const Series cpu = a.to(Platform::CPU);
          return nonzero(cpu).to(Platform::CUDA);
        });
  }

  // Torch returns a 2D int64 tensor of indices (nnz x ndim). For scalar, returns either (1 x 0)??;
  // We'll follow: if scalar and nonzero -> (1 x 0), else (0 x 0).
  const auto nd = a.dim();
  auto mask = (nd == 0) ? a.ne(0.0) : a.ne(0.0).contiguous(); // bool mask
  const bool* mp = reinterpret_cast<const bool*>(mask.raw_data());
  const auto n = mask.numel();
  std::int64_t count = 0;
  for (std::int64_t i=0;i<n;++i) if (mp[i]) ++count;

  std::vector<std::int64_t> out_sizes;
  if (nd == 0) out_sizes = {count, 0};
  else out_sizes = {count, nd};

  Series out = pluss::codem::factory::empty(out_sizes, ScalarType::Int64, a.platform());
  auto* op = reinterpret_cast<std::int64_t*>(out.raw_mutable_data());

  if (count == 0) return out;
  if (nd == 0) return out;

  // Precompute strides for row-major index unraveling
  std::vector<std::int64_t> strides((std::size_t)nd, 1);
  for (std::int64_t d = nd-2; d >= 0; --d) {
    strides[(std::size_t)d] = strides[(std::size_t)(d+1)] * a.sizes()[(std::size_t)(d+1)];
  }

  std::int64_t row = 0;
  for (std::int64_t lin=0; lin<n; ++lin) {
    if (!mp[lin]) continue;
    std::int64_t rem = lin;
    for (std::int64_t d=0; d<nd; ++d) {
      const auto s = strides[(std::size_t)d];
      const auto idx = rem / s;
      rem -= idx * s;
      op[row*nd + d] = idx;
    }
    ++row;
  }
  return out;
}

static bool same_numel(std::span<const std::int64_t> a, std::span<const std::int64_t> b) {
  return compute_numel(a) == compute_numel(b);
}

static bool can_view_as(const Series& x, std::span<const std::int64_t> new_sizes) {
  // Conservative v0: only contiguous may view.
  return x.is_contiguous() && same_numel(x.sizes(), new_sizes);
}

Series mps_cat_along_dim_(const std::vector<Series>& xs_in, std::int64_t dim, std::string_view op_name) {
  PLUSS_CHECK(!xs_in.empty(), std::string(op_name) + ": expected at least one tensor");
  const ScalarType target_dt = xs_in.front().scalar_type();
  const bool supports_direct =
      native::mps::supports_scatter(target_dt, ScalarType::Int64, target_dt);
  const bool supports_f32 =
      native::mps::supports_scatter(ScalarType::Float32, ScalarType::Int64, ScalarType::Float32);
  const bool use_f32_lane = !supports_direct && mps_exact_f32_roundtrip_lane_dtype_(target_dt) && supports_f32;
  require_mps_support_or_policy_(
      supports_direct || use_f32_lane,
      std::string(op_name));

  const auto nd = xs_in.front().dim();
  PLUSS_CHECK(nd >= 1, std::string(op_name) + ": scalar tensors are not supported");

  if (dim < 0) dim += nd;
  PLUSS_CHECK(dim >= 0 && dim < nd, std::string(op_name) + ": dim out of range");

  std::vector<Series> xs;
  xs.reserve(xs_in.size());
  for (const auto& t : xs_in) {
    PLUSS_CHECK(t.defined(), std::string(op_name) + ": undefined tensor");
    PLUSS_CHECK(t.platform() == Platform::MPS, std::string(op_name) + ": expected MPS tensors");
    PLUSS_CHECK(t.scalar_type() == target_dt,
                std::string(op_name) + ": dtype mismatch across inputs");
    PLUSS_CHECK(t.dim() == nd, std::string(op_name) + ": rank mismatch");
    xs.push_back(t.is_contiguous() ? t : t.contiguous());
  }

  std::vector<std::int64_t> out_sizes(xs.front().sizes().begin(), xs.front().sizes().end());
  std::int64_t cat_len = 0;
  for (const auto& t : xs) {
    for (std::int64_t d = 0; d < nd; ++d) {
      if (d == dim) continue;
      PLUSS_CHECK(
          t.sizes()[static_cast<std::size_t>(d)] == out_sizes[static_cast<std::size_t>(d)],
          std::string(op_name) + ": non-concatenation dimensions must match");
    }
    cat_len += t.sizes()[static_cast<std::size_t>(dim)];
  }
  out_sizes[static_cast<std::size_t>(dim)] = cat_len;

  const ScalarType work_dt = supports_direct ? target_dt : ScalarType::Float32;
  Series out = pluss::codem::factory::empty(out_sizes, work_dt, Platform::MPS);
  std::int64_t offset = 0;
  for (const auto& t : xs) {
    const auto& ts = t.sizes();
    const std::int64_t dlen = ts[static_cast<std::size_t>(dim)];
    std::int64_t outer = 1;
    std::int64_t inner = 1;
    for (std::int64_t d = 0; d < dim; ++d) outer *= ts[static_cast<std::size_t>(d)];
    for (std::int64_t d = dim + 1; d < nd; ++d) inner *= ts[static_cast<std::size_t>(d)];

    Series idx_cpu = pluss::codem::factory::empty(ts, ScalarType::Int64, Platform::CPU);
    auto* ip = reinterpret_cast<std::int64_t*>(idx_cpu.raw_mutable_data());
    for (std::int64_t o = 0; o < outer; ++o) {
      const std::int64_t base_o = o * dlen * inner;
      for (std::int64_t k = 0; k < dlen; ++k) {
        const std::int64_t dst = offset + k;
        const std::int64_t base_ok = base_o + k * inner;
        for (std::int64_t i = 0; i < inner; ++i) {
          ip[base_ok + i] = dst;
        }
      }
    }
    const Series idx = idx_cpu.to(Platform::MPS);
    const Series src = (work_dt == target_dt) ? t : t.to(work_dt);
    native::mps::scatter_set_(out, dim, idx, src);
    offset += dlen;
  }
  if (work_dt != target_dt) {
    out = out.to(target_dt);
  }
  return out;
}

} // namespace pluss::codem

namespace pluss::series {

codem::Series undefined() {
  return codem::Series();
}

} // namespace pluss::series

namespace pluss::codem {

using namespace ops_internal;

// The sizes a view or reshape was asked for, with a single -1 worked out from the number of elements.
static std::vector<std::int64_t> inferred_shape_(pluss::msharp::RangeView::Int requested, std::int64_t numel,
                                                 const char* op) {
  std::vector<std::int64_t> shape(requested.begin(), requested.end());
  std::int64_t known = 1;
  std::ptrdiff_t unknown = -1;
  for (std::size_t i = 0; i < shape.size(); ++i) {
    if (shape[i] == -1) {
      PLUSS_CHECK(unknown < 0, std::string(op) + ": only one size can be -1");
      unknown = static_cast<std::ptrdiff_t>(i);
      continue;
    }
    PLUSS_CHECK(shape[i] >= 0, std::string(op) + ": sizes must be non-negative, or -1 to be inferred; got " +
                                   std::to_string(shape[i]));
    known *= shape[i];
  }
  if (unknown < 0) return shape;
  PLUSS_CHECK(known != 0, std::string(op) + ": -1 is ambiguous when another size is 0");
  PLUSS_CHECK(numel % known == 0, std::string(op) + ": " + std::to_string(numel) +
                                      " elements do not divide into the other sizes, whose product is " +
                                      std::to_string(known));
  shape[static_cast<std::size_t>(unknown)] = numel / known;
  return shape;
}

Series Series::view(pluss::msharp::RangeView::Int requested) const {
  if (!defined()) PLUSS_FAIL("view: undefined");
  const std::vector<std::int64_t> new_sizes = inferred_shape_(requested, numel(), "view");
  if (!can_view_as(*this, new_sizes)) {
    // can_view_as() checks two independent conditions (is_contiguous() and
    // same_numel()); collapsing both into one "requires contiguous"
    // message hides a genuine numel mismatch behind a contiguity-sounding
    // error, which is misleading to debug -- report whichever actually
    // failed, with the concrete numbers, instead of a fixed string.
    if (!same_numel(sizes(), new_sizes)) {
      std::int64_t target_numel = 1;
      for (auto s : new_sizes) target_numel *= s;
      PLUSS_FAIL("view: shape's number of elements (" + std::to_string(target_numel) +
                 ") must match the current number of elements (" + std::to_string(numel()) + ")");
    }
    PLUSS_FAIL("view: requires contiguous in v0");
  }
  auto impl = pluss::msharp::make_intrusive<SeriesImpl>(
      impl_->storage(), impl_->storage_offset_elems(),
      std::vector<std::int64_t>(new_sizes.begin(), new_sizes.end()),
      contiguous_strides(new_sizes),
      scalar_type(),
      platform());
  Series out = ops_internal::SeriesFactoryAccess::wrap(std::move(impl));
  maybe_link_unary_op_(
      out,
      *this,
      [shape = std::vector<std::int64_t>(sizes().begin(), sizes().end())](const Series& out_sens) {
        return out_sens.reshape(shape);
      });
  maybe_link_alias_lineage_(out, *this, "view");
  return out;
}

Series Series::reshape(pluss::msharp::RangeView::Int requested) const {
  if (!defined()) PLUSS_FAIL("reshape: undefined");
  const std::vector<std::int64_t> new_sizes = inferred_shape_(requested, numel(), "reshape");
  if (can_view_as(*this, new_sizes)) return view(new_sizes);
  Series c = contiguous();
  // Preserve reverse-mode connectivity through the contiguous staging copy
  // used by reshape fallback for non-contiguous inputs.
  maybe_link_unary_op_(c, *this, "reshape_contiguous", [](const Series& g) { return g; });
  return c.view(new_sizes);
}

Series Series::transpose(std::int64_t d0, std::int64_t d1) const {
  if (!defined()) PLUSS_FAIL("transpose: undefined");
  if (dim() == 0 && (d0 == 0 || d0 == -1) && (d1 == 0 || d1 == -1)) return *this;  // a 0-d input has one (trivial) dimension, as in ATen
  const auto nd = dim();
  if (d0 < 0) d0 += nd;
  if (d1 < 0) d1 += nd;
  if (d0 < 0 || d0 >= nd || d1 < 0 || d1 >= nd) PLUSS_FAIL("transpose: dim out of range");
  if (d0 == d1) return *this;

  auto ns = std::vector<std::int64_t>(sizes().begin(), sizes().end());
  auto nt = std::vector<std::int64_t>(strides().begin(), strides().end());
  std::swap(ns[static_cast<std::size_t>(d0)], ns[static_cast<std::size_t>(d1)]);
  std::swap(nt[static_cast<std::size_t>(d0)], nt[static_cast<std::size_t>(d1)]);

  auto impl = pluss::msharp::make_intrusive<SeriesImpl>(
      impl_->storage(), impl_->storage_offset_elems(),
      std::move(ns), std::move(nt),
      scalar_type(),
      platform());
  Series out = ops_internal::SeriesFactoryAccess::wrap(std::move(impl));
  maybe_link_unary_op_(
      out,
      *this,
      [d0, d1](const Series& out_sens) {
        return out_sens.transpose(d0, d1);
      });
  maybe_link_alias_lineage_(out, *this, "transpose");
  return out;
}


Series Series::permute(pluss::msharp::RangeView::Int dims) const {
  if (!defined()) PLUSS_FAIL("permute: undefined");
  const auto nd = dim();
  PLUSS_CHECK((std::int64_t)dims.size() == nd, "permute: dims must have length == dim()");
  std::vector<std::int64_t> dd(dims.begin(), dims.end());
  // normalize negatives
  for (auto& d : dd) { if (d < 0) d += nd; }
  std::vector<std::uint8_t> seen((std::size_t)nd, 0);
  for (auto d : dd) {
    PLUSS_CHECK(d >= 0 && d < nd, "permute: dim out of range");
    PLUSS_CHECK(!seen[(std::size_t)d], "permute: duplicate dim");
    seen[(std::size_t)d] = 1;
  }
  auto ns = std::vector<std::int64_t>(nd);
  auto nt = std::vector<std::int64_t>(nd);
  for (std::int64_t i=0;i<nd;++i) {
    ns[(std::size_t)i] = sizes()[(std::size_t)dd[(std::size_t)i]];
    nt[(std::size_t)i] = strides()[(std::size_t)dd[(std::size_t)i]];
  }
  auto impl = pluss::msharp::make_intrusive<SeriesImpl>(
      impl_->storage(), impl_->storage_offset_elems(),
      std::move(ns), std::move(nt),
      scalar_type(),
      platform());
  Series out = ops_internal::SeriesFactoryAccess::wrap(std::move(impl));
  std::vector<std::int64_t> inv(static_cast<std::size_t>(nd), 0);
  for (std::int64_t i = 0; i < nd; ++i) {
    inv[static_cast<std::size_t>(dd[static_cast<std::size_t>(i)])] = i;
  }
  maybe_link_unary_op_(
      out,
      *this,
      [inv](const Series& out_sens) {
        return out_sens.permute(inv);
      });
  maybe_link_alias_lineage_(out, *this, "permute");
  return out;
}

Series Series::unsqueeze(std::int64_t dim_) const {
  if (!defined()) PLUSS_FAIL("unsqueeze: undefined");
  const auto nd = dim();
  if (dim_ < 0) dim_ += (nd + 1);
  PLUSS_CHECK(dim_ >= 0 && dim_ <= nd, "unsqueeze: dim out of range");
  auto ns = std::vector<std::int64_t>(sizes().begin(), sizes().end());
  auto nt = std::vector<std::int64_t>(strides().begin(), strides().end());
  ns.insert(ns.begin() + dim_, 1);
  std::int64_t stride = 1;
  if (nd == 0) stride = 1;
  else if (dim_ == nd) stride = nt.back();
  else stride = nt[(std::size_t)dim_] * ns[(std::size_t)dim_+1];
  nt.insert(nt.begin() + dim_, stride);
  auto impl = pluss::msharp::make_intrusive<SeriesImpl>(
      impl_->storage(), impl_->storage_offset_elems(),
      std::move(ns), std::move(nt),
      scalar_type(),
      platform());
  const auto orig_shape = std::vector<std::int64_t>(sizes().begin(), sizes().end());
  Series out = ops_internal::SeriesFactoryAccess::wrap(std::move(impl));
  maybe_link_unary_op_(
      out,
      *this,
      [shape = std::move(orig_shape)](const Series& out_sens) {
        return out_sens.reshape(shape);
      });
  maybe_link_alias_lineage_(out, *this, "unsqueeze");
  return out;
}

Series Series::squeeze() const {
  if (!defined()) PLUSS_FAIL("squeeze: undefined");
  const auto nd = dim();
  std::vector<std::int64_t> ns;
  std::vector<std::int64_t> nt;
  ns.reserve((std::size_t)nd);
  nt.reserve((std::size_t)nd);
  for (std::int64_t i=0;i<nd;++i) {
    if (sizes()[(std::size_t)i] == 1) continue;
    ns.push_back(sizes()[(std::size_t)i]);
    nt.push_back(strides()[(std::size_t)i]);
  }
  auto impl = pluss::msharp::make_intrusive<SeriesImpl>(
      impl_->storage(), impl_->storage_offset_elems(),
      std::move(ns), std::move(nt),
      scalar_type(),
      platform());
  const auto orig_shape = std::vector<std::int64_t>(sizes().begin(), sizes().end());
  Series out = ops_internal::SeriesFactoryAccess::wrap(std::move(impl));
  maybe_link_unary_op_(
      out,
      *this,
      [shape = std::move(orig_shape)](const Series& out_sens) {
        return out_sens.reshape(shape);
      });
  maybe_link_alias_lineage_(out, *this, "squeeze");
  return out;
}

Series Series::squeeze(std::int64_t dim_) const {
  if (!defined()) PLUSS_FAIL("squeeze(dim): undefined");
  const auto nd = dim();
  if (dim_ < 0) dim_ += nd;
  PLUSS_CHECK(dim_ >= 0 && dim_ < nd, "squeeze(dim): dim out of range");
  if (sizes()[(std::size_t)dim_] != 1) return *this;
  auto ns = std::vector<std::int64_t>(sizes().begin(), sizes().end());
  auto nt = std::vector<std::int64_t>(strides().begin(), strides().end());
  ns.erase(ns.begin() + dim_);
  nt.erase(nt.begin() + dim_);
  auto impl = pluss::msharp::make_intrusive<SeriesImpl>(
      impl_->storage(), impl_->storage_offset_elems(),
      std::move(ns), std::move(nt),
      scalar_type(),
      platform());
  const auto orig_shape = std::vector<std::int64_t>(sizes().begin(), sizes().end());
  Series out = ops_internal::SeriesFactoryAccess::wrap(std::move(impl));
  maybe_link_unary_op_(
      out,
      *this,
      [shape = std::move(orig_shape)](const Series& out_sens) {
        return out_sens.reshape(shape);
      });
  maybe_link_alias_lineage_(out, *this, "squeeze");
  return out;
}

Series Series::flatten(std::int64_t start_dim, std::int64_t end_dim) const {
  if (!defined()) PLUSS_FAIL("flatten: undefined");
  const auto nd = dim();
  if (nd == 0) {
    const bool start_ok = (start_dim == 0 || start_dim == -1);
    const bool end_ok = (end_dim == 0 || end_dim == -1);
    PLUSS_CHECK(start_ok, "flatten: start_dim out of range");
    PLUSS_CHECK(end_ok, "flatten: end_dim out of range");
    return reshape({1});
  }
  if (start_dim < 0) start_dim += nd;
  if (end_dim < 0) end_dim += nd;
  PLUSS_CHECK(start_dim >= 0 && start_dim < nd, "flatten: start_dim out of range");
  PLUSS_CHECK(end_dim >= 0 && end_dim < nd, "flatten: end_dim out of range");
  PLUSS_CHECK(start_dim <= end_dim, "flatten: start_dim must be <= end_dim");

  std::vector<std::int64_t> new_sizes;
  new_sizes.reserve((std::size_t)nd - (std::size_t)(end_dim-start_dim));
  for (std::int64_t i=0;i<start_dim;++i) new_sizes.push_back(sizes()[(std::size_t)i]);
  std::int64_t flat = 1;
  for (std::int64_t i=start_dim;i<=end_dim;++i) flat *= sizes()[(std::size_t)i];
  new_sizes.push_back(flat);
  for (std::int64_t i=end_dim+1;i<nd;++i) new_sizes.push_back(sizes()[(std::size_t)i]);

  return reshape(new_sizes);
}

Series Series::norm(double p) const {
  if (!defined()) PLUSS_FAIL("norm: undefined");
  // complex norms use abs-based definition

  if (p == 2.0) {
    Series mag = this->abs();
    auto y = ops_internal::sum(mag.mul(mag));
    return y.sqrt();
  }
  if (p == 1.0) {
    return ops_internal::sum(this->abs());
  }
  if (std::isinf(p)) {
    return ops_internal::amax(this->abs());
  }
  // general p-norm: (sum |x|^p)^(1/p)
  auto y = ops_internal::sum(this->abs().pow(p));
  return y.pow(1.0/p);
}

Series Series::norm(double p, std::int64_t dim_, bool keepdim) const {
  if (!defined()) PLUSS_FAIL("norm(dim): undefined");
  // complex norms use abs-based definition

  if (p == 2.0) {
    Series mag = this->abs();
    auto y = mag.mul(mag).sum(dim_, keepdim);
    return y.sqrt();
  }
  if (p == 1.0) {
    return this->abs().sum(dim_, keepdim);
  }
  if (std::isinf(p)) {
    return this->abs().amax(dim_, keepdim);
  }
  auto y = this->abs().pow(p).sum(dim_, keepdim);
  return y.pow(1.0 / p);
}

static void check_float_for_var(const Series& a, const char* name) {
  const auto dt = a.scalar_type();
  const bool ok = (dt == ScalarType::Float64 || dt == ScalarType::Float32 || dt == ScalarType::Float16 || dt == ScalarType::BFloat16);
  PLUSS_CHECK(ok, std::string(name) + ": expects floating dtype");
}

// Tracked expressions keep the differentiable composition below.
static bool fused_moment_ok(const Series& x) {
  return x.defined() && x.platform()==Platform::CPU && x.is_contiguous() &&
         (x.scalar_type()==ScalarType::Float32 || x.scalar_type()==ScalarType::Float64) &&
         !series_tape::tracks_slope(x);
}

static Series fused_moment(const Series& x, bool unbiased, bool root, bool last_axis=false, bool keepdim=false) {
  std::vector<std::int64_t> shape;
  if (last_axis) {
    shape.assign(x.sizes().begin(),x.sizes().end()-1);
    if (keepdim) shape.push_back(1);
  }
  auto out=factory::empty(shape,x.scalar_type(),Platform::CPU);
  native::cpu::moments_cpu(x,out,last_axis ? x.sizes().back() : x.numel(),unbiased,root);
  return out;
}

Series Series::var(bool unbiased) const {
  if (cpu_fp8(*this)) return to(ScalarType::Float32).var(unbiased);
  // E[|z - E[z]|^2] is the sum of the component variances.
  if (platform() == Platform::CPU && dtype_of(scalar_type()).is_complex())
    return ops_internal::real(*this).var(unbiased).add(
        ops_internal::imag(*this).var(unbiased));
  if (fused_moment_ok(*this)) return fused_moment(*this,unbiased,false);
  check_float_for_var(*this, "var");
  auto aa = contiguous();
  const auto n = aa.numel();
  if (n == 0) {  // variance of nothing is NaN, as in ATen
    return pluss::codem::factory::full({}, std::numeric_limits<double>::quiet_NaN(), scalar_type()).to(platform());
  }

  // Backend-agnostic formulation that keeps computation on the active platform.
  ScalarType acc_dt = aa.scalar_type();
  if (acc_dt == ScalarType::Float16 || acc_dt == ScalarType::BFloat16) {
    acc_dt = ScalarType::Float32;
  }
  // Float32 data accumulates in double on the CPU so that squares of large values do not overflow (as ATen).
  if (acc_dt == ScalarType::Float32 && platform() == Platform::CPU) acc_dt = ScalarType::Float64;
  auto x = aa.to(acc_dt);
  auto mu = x.mean();
  auto centered = x.sub(mu);
  auto v = centered.mul(centered).mean();

  if (unbiased) {  // n == 1 divides by zero: NaN, as in ATen
    const double corr = static_cast<double>(n) / static_cast<double>(n - 1);
    v = v.mul(corr);
  }
  return v.to(scalar_type());
}

Series Series::var(std::int64_t dim_, bool unbiased, bool keepdim) const {
  if (cpu_fp8(*this)) return to(ScalarType::Float32).var(dim_, unbiased, keepdim);
  // E[|z - E[z]|^2] is the sum of the component variances.
  if (platform() == Platform::CPU && dtype_of(scalar_type()).is_complex())
    return ops_internal::real(*this).var(dim_, unbiased, keepdim).add(
        ops_internal::imag(*this).var(dim_, unbiased, keepdim));
  if (fused_moment_ok(*this) && dim()>0 && (dim_==-1 || dim_==dim()-1))
    return fused_moment(*this,unbiased,false,true,keepdim);
  check_float_for_var(*this, "var(dim)");
  if (dim() == 0 && (dim_ == 0 || dim_ == -1)) {  // a 0-d input is one element (as ATen)
    return this->reshape(std::vector<std::int64_t>{1}).var(0, unbiased, false);
  }
  const std::int64_t rank = dim();
  const std::int64_t normalized_dim = dim_ < 0 ? dim_ + rank : dim_;
  PLUSS_CHECK(normalized_dim >= 0 && normalized_dim < rank, "var(dim): dim out of range");
  const double n = static_cast<double>(sizes()[static_cast<std::size_t>(normalized_dim)]);
  // Float32 data accumulates in double on the CPU so that squares of large values do not overflow (as ATen).
  const bool widen = scalar_type() == ScalarType::Float32 && platform() == Platform::CPU;
  const Series src = widen ? this->to(ScalarType::Float64) : *this;
  auto m = src.mean(dim_, true);
  auto diff = src.sub(m);
  auto v = diff.mul(diff).mean(dim_, keepdim);
  if (unbiased) {
    auto corr = pluss::codem::factory::full(std::span<const std::int64_t>{}, n / (n - 1.0), v.scalar_type())
                    .to(v.platform());
    v = v.mul(corr);
  }
  return widen ? v.to(ScalarType::Float32) : v;
}

// Use identical centered coordinates in the forward and reverse passes.
// A small spread around a large offset may have an unrepresentable mean.
struct LayerStatistics {
  double origin, offset, inverse, scale;
  double normalize(double x) const { return ((x*scale-origin)-offset)*inverse; }
  double rstd() const { return scale*inverse; }
};

template<class T>
static LayerStatistics layer_statistics_(const T* x,std::int64_t m,double eps) {
  const double origin=x[0];
  double sums[8]{}, squares[8]{};
  // Expose independent lanes without a variable-index stack update
  // per element. Preserve the same eight accumulation chains.
  std::int64_t at=0;
  for (;at+8<=m;at+=8)
    for (int j=0;j<8;++j) sums[j]+=double(x[at+j])-origin;
  for (;at<m;++at) sums[at%8]+=double(x[at])-origin;
  double offset=0;
  for (double v:sums) offset+=v;
  offset/=m;
  for (at=0;at+8<=m;at+=8) {
    for (int j=0;j<8;++j) {
      const double delta=(double(x[at+j])-origin)-offset;
      squares[j]+=delta*delta;
    }
  }
  for (;at<m;++at) {
    const double delta=(double(x[at])-origin)-offset;
    squares[at%8]+=delta*delta;
  }
  double ss=0;
  for (double v:squares) ss+=v;
  if (std::isfinite(ss) && (ss>=std::numeric_limits<double>::min() || eps>0))
    return {origin,offset,1./std::sqrt(ss/m+eps),1.};
  // Scale rare extreme rows before subtracting or squaring large magnitudes.
  double peak=0;
  for (std::int64_t i=0;i<m;++i) peak=std::max(peak,std::abs(double(x[i])));
  if (!std::isfinite(peak) || peak==0) return {0,0,std::numeric_limits<double>::quiet_NaN(),1};
  const double scale=std::ldexp(1.,std::min(1023,-std::ilogb(peak)));
  const double base=origin*scale;
  double mu=0;
  for (std::int64_t i=0;i<m;++i) mu+=double(x[i])*scale-base;
  mu/=m;
  double var=0;
  for (std::int64_t i=0;i<m;++i) {
    const double d=(double(x[i])*scale-base)-mu;
    var+=d*d;
  }
  return {base,mu,1./std::hypot(std::sqrt(var/m),std::sqrt(eps)*scale),scale};
}

// Compute row statistics and normalize directly without allocating centered tensors.
template <typename T>
static void layer_norm_fused_forward_(const T* x, const T* w, const T* b, T* y, std::int64_t rows, std::int64_t m, double eps) {
  pluss::msharp::parallel_for(0, rows, std::max<std::int64_t>(1, (1 << 14) / std::max<std::int64_t>(m, 1)),
                              [&](std::int64_t begin, std::int64_t end) {
    for (std::int64_t r = begin; r < end; ++r) {
      const T* xr = x + r * m;
      T* yr = y + r * m;
      const auto stats=layer_statistics_(xr,m,eps);
      if (!w && !b && stats.scale==1.) {
        for (std::int64_t i=0;i<m;++i)
          yr[i]=static_cast<T>(((double(xr[i])-stats.origin)-stats.offset)*stats.inverse);
        continue;
      }
      for (std::int64_t i = 0; i < m; ++i) {
        double v = stats.normalize(xr[i]);
        if (w != nullptr) v *= w[i];
        if (b != nullptr) v += b[i];
        yr[i] = static_cast<T>(v);
      }
    }
  });
}

template <typename T>
static void layer_norm_fused_backward_(const T* x, const T* g, const T* w, T* dx, T* dw, T* db, std::int64_t rows,
                                       std::int64_t m, double eps) {
  std::mutex merge;
  std::vector<double> total_w(dw != nullptr ? static_cast<std::size_t>(m) : 0, 0.0);
  std::vector<double> total_b(db != nullptr ? static_cast<std::size_t>(m) : 0, 0.0);
  pluss::msharp::parallel_for(0, rows, std::max<std::int64_t>(1, (1 << 14) / std::max<std::int64_t>(m, 1)),
                              [&](std::int64_t begin, std::int64_t end) {
    std::vector<double> lw(total_w.size(), 0.0), lb(total_b.size(), 0.0);
    for (std::int64_t r = begin; r < end; ++r) {
      const T* xr = x + r * m;
      const T* gr = g + r * m;
      const auto stats=layer_statistics_(xr,m,eps);
      const double rstd=stats.rstd();
      double mean_dxhat = 0.0, mean_dxhat_xhat = 0.0;
      for (std::int64_t i = 0; i < m; ++i) {
        const double xhat = stats.normalize(xr[i]);
        const double dxhat = w != nullptr ? gr[i] * static_cast<double>(w[i]) : static_cast<double>(gr[i]);
        mean_dxhat += dxhat;
        mean_dxhat_xhat += dxhat * xhat;
        if (dw != nullptr) lw[static_cast<std::size_t>(i)] += gr[i] * xhat;
        if (db != nullptr) lb[static_cast<std::size_t>(i)] += gr[i];
      }
      mean_dxhat /= static_cast<double>(m);
      mean_dxhat_xhat /= static_cast<double>(m);
      if (dx != nullptr) {
        T* dxr = dx + r * m;
        for (std::int64_t i = 0; i < m; ++i) {
          const double xhat = stats.normalize(xr[i]);
          const double dxhat = w != nullptr ? gr[i] * static_cast<double>(w[i]) : static_cast<double>(gr[i]);
          dxr[i] = static_cast<T>(rstd * (dxhat - mean_dxhat - xhat * mean_dxhat_xhat));
        }
      }
    }
    std::lock_guard<std::mutex> lock(merge);
    for (std::size_t i = 0; i < lw.size(); ++i) total_w[i] += lw[i];
    for (std::size_t i = 0; i < lb.size(); ++i) total_b[i] += lb[i];
  });
  for (std::size_t i = 0; i < total_w.size(); ++i) dw[i] = static_cast<T>(total_w[i]);
  for (std::size_t i = 0; i < total_b.size(); ++i) db[i] = static_cast<T>(total_b[i]);
}

Series Series::layer_norm(pluss::msharp::RangeView::Int normalized_shape, const Series& weight,
                           const Series& bias, double eps) const {
  const Series& a = *this;
  const std::int64_t nd = a.dim();
  const std::int64_t k = static_cast<std::int64_t>(normalized_shape.size());
  PLUSS_CHECK(dtype_of(a.scalar_type()).is_floating(),
              "layer_norm: input must have a floating-point dtype");
  PLUSS_CHECK(k >= 1, "layer_norm: normalized_shape must contain at least one dimension");
  PLUSS_CHECK(k <= nd, "layer_norm: normalized_shape rank exceeds input rank");
  PLUSS_CHECK(std::isfinite(eps) && eps >= 0.0,
              "layer_norm: eps must be finite and non-negative");

  const auto input_shape = a.sizes();
  // weight and bias are each optional.
  const auto fits = [&](const Series& affine, const std::string& name) {
    if (!affine.defined()) return;
    PLUSS_CHECK(affine.platform() == a.platform(), "layer_norm: input and " + name + " must be on the same platform");
    PLUSS_CHECK(affine.scalar_type() == a.scalar_type(), "layer_norm: input and " + name + " must have the same dtype");
    const auto shape = affine.sizes();
    PLUSS_CHECK(shape.size() == normalized_shape.size() &&
                    std::equal(shape.begin(), shape.end(), normalized_shape.begin()),
                "layer_norm: " + name + " shape must equal normalized_shape");
  };
  fits(weight, "weight");
  fits(bias, "bias");
  PLUSS_CHECK(std::equal(normalized_shape.begin(), normalized_shape.end(), input_shape.end() - k),
              "layer_norm: normalized_shape must match the input's trailing dimensions");
  std::vector<std::int64_t> dims_vec(static_cast<std::size_t>(k));
  for (std::int64_t i = 0; i < k; ++i) dims_vec[static_cast<std::size_t>(i)] = nd - k + i;

  Series out = pluss::series::undefined();
  const bool fused = a.platform() == Platform::CPU &&
                     (a.scalar_type() == ScalarType::Float32 || a.scalar_type() == ScalarType::Float64) &&
                     (!weight.defined() || weight.platform() == Platform::CPU) &&
                     (!bias.defined() || bias.platform() == Platform::CPU);
  std::int64_t inner = 1;
  for (std::int64_t i = nd - k; i < nd; ++i) inner *= input_shape[static_cast<std::size_t>(i)];
  const std::int64_t outer = inner > 0 ? a.numel() / inner : 0;
  if (fused && inner > 0) {
    const Series aa = a.contiguous();
    const Series wc = weight.defined() ? weight.contiguous() : weight;
    const Series bc = bias.defined() ? bias.contiguous() : bias;
    out = pluss::codem::factory::empty(a.sizes(), a.scalar_type(), a.platform());
    if (a.scalar_type() == ScalarType::Float32) {
      layer_norm_fused_forward_(reinterpret_cast<const float*>(aa.raw_data()),
                                weight.defined() ? reinterpret_cast<const float*>(wc.raw_data()) : nullptr,
                                bias.defined() ? reinterpret_cast<const float*>(bc.raw_data()) : nullptr,
                                reinterpret_cast<float*>(out.raw_data()), outer, inner, eps);
    } else {
      layer_norm_fused_forward_(reinterpret_cast<const double*>(aa.raw_data()),
                                weight.defined() ? reinterpret_cast<const double*>(wc.raw_data()) : nullptr,
                                bias.defined() ? reinterpret_cast<const double*>(bc.raw_data()) : nullptr,
                                reinterpret_cast<double*>(out.raw_data()), outer, inner, eps);
    }
  } else {
    // The mean/center/var/rsqrt chain here is purely for a throwaway forward
    // value; the analytic reverse rule below recomputes it fresh from `a`,
    // so building tape nodes for these intermediates would be pure waste
    // (same reasoning as softmax()/logsumexp() above).
    series_tape::DisableGrad no_grad;
    const Series aa = a.contiguous();
    const Series mu = aa.mean(dims_vec, true);
    const Series xc = aa.sub(mu);
    const Series var = xc.mul(xc).mean(dims_vec, true);
    const Series rstd = var.add(eps).rsqrt();
    const Series xhat = xc.mul(rstd);
    out = weight.defined() ? xhat.mul(weight) : xhat;
    if (bias.defined()) out = out.add(bias);
  }

  const bool ta = series_tape::tracks_slope(a);
  const bool tw = weight.defined() && series_tape::tracks_slope(weight);
  const bool tb = bias.defined() && series_tape::tracks_slope(bias);
  if (series_tape::recording_enabled() && (ta || tw || tb)) {
    auto link = std::make_shared<series_tape::SourceLink>();
    link->op_name = "layer_norm";
    link->parents = {a};
    if (weight.defined()) link->parents.push_back(weight);
    if (bias.defined()) link->parents.push_back(bias);
    // Analytic layer-norm VJP (mean/var reduced jointly over dims_vec):
    //   dxhat   = g * weight                        (broadcasts over batch dims)
    //   dweight = sum(g * xhat, batch dims)
    //   dbias   = sum(g, batch dims)
    //   dx      = rstd * (dxhat - mean(dxhat, dims) - xhat * mean(dxhat*xhat, dims))
    // xhat/rstd are recomputed fresh from `a` here (tracked ops, not the
    // DisableGrad-detached forward values above) so a second differentiation
    // keeps their dependency on `a`/`weight`/`bias` in the graph.
    link->propagate = [a, weight, bias, dims_vec, eps, ta, tw, tb, fused, inner, outer](const Series& g) {
      if (fused && inner > 0 && !series_tape::recording_enabled() && g.scalar_type() == a.scalar_type() &&
          g.platform() == Platform::CPU && g.sizes() == a.sizes()) {
        const Series ac = a.contiguous();
        const Series gc = g.contiguous();
        const Series wc = weight.defined() ? weight.contiguous() : weight;
        Series dx = ta ? pluss::codem::factory::empty(a.sizes(), a.scalar_type(), a.platform()) : pluss::series::undefined();
        Series dw = tw ? pluss::codem::factory::empty(weight.sizes(), a.scalar_type(), a.platform()) : pluss::series::undefined();
        Series db = tb ? pluss::codem::factory::empty(bias.sizes(), a.scalar_type(), a.platform()) : pluss::series::undefined();
        const auto run = [&](auto tag) {
          using T = decltype(tag);
          layer_norm_fused_backward_(reinterpret_cast<const T*>(ac.raw_data()), reinterpret_cast<const T*>(gc.raw_data()),
                                     weight.defined() ? reinterpret_cast<const T*>(wc.raw_data()) : nullptr,
                                     ta ? reinterpret_cast<T*>(dx.raw_data()) : nullptr,
                                     tw ? reinterpret_cast<T*>(dw.raw_data()) : nullptr,
                                     tb ? reinterpret_cast<T*>(db.raw_data()) : nullptr, outer, inner, eps);
        };
        if (a.scalar_type() == ScalarType::Float32) run(float{}); else run(double{});
        if (tw) series_tape::accumulate_sensitivity(weight, dw);
        if (tb) series_tape::accumulate_sensitivity(bias, db);
        if (ta) series_tape::accumulate_sensitivity(a, dx);
        return;
      }
      const Series aa = a.contiguous();
      const Series mu = aa.mean(dims_vec, true);
      const Series xc = aa.sub(mu);
      const Series var = xc.mul(xc).mean(dims_vec, true);
      const Series rstd = var.add(eps).rsqrt();
      const Series xhat = xc.mul(rstd);
      if (tw) {
        const Series dweight = reduce_broadcasted_sensitivity_to_like_(g.mul(xhat), weight, "layer_norm");
        series_tape::accumulate_sensitivity(weight, dweight);
      }
      if (tb) {
        const Series dbias = reduce_broadcasted_sensitivity_to_like_(g, bias, "layer_norm");
        series_tape::accumulate_sensitivity(bias, dbias);
      }
      if (ta) {
        const Series dxhat = weight.defined() ? g.mul(weight) : g;
        const Series mean_dxhat = dxhat.mean(dims_vec, true);
        const Series mean_dxhat_xhat = dxhat.mul(xhat).mean(dims_vec, true);
        const Series dx = rstd.mul(dxhat.sub(mean_dxhat).sub(xhat.mul(mean_dxhat_xhat)));
        series_tape::accumulate_sensitivity(a, dx);
      }
    };
    series_tape::bind_source_link(out, std::move(link));
  }
  return out;
}

// On a GPU the variance is formed in float32, where the squares of large values overflow. The deviation is measured
// in units of the largest magnitude (held fixed for the gradient), which cancels in the root. `top` is that magnitude
// with the reduced dimensions kept; `shape_out` turns it into the shape of the result.
static Series gpu_scaled_std_(const Series& x, const std::function<Series()>& top_kept,
                              const std::function<Series(const Series&)>& variance,
                              const std::function<Series(const Series&)>& shape_out) {
  Series unit = pluss::series::undefined();
  {
    series_tape::DisableGrad no_grad;
    const Series top = top_kept();
    unit = where(gt(top, scalar_like_(top, 0.0)), top, scalar_like_(top, 1.0));
  }
  // Two steps of the square root, so that neither the reciprocal of the scale nor the scaled values leave the normal
  // float range (a GPU flushes the small ones to zero).
  const Series half = unit.sqrt();
  return variance(x.div(half).div(half)).sqrt().mul(shape_out(half)).mul(shape_out(half));
}

Series Series::std(bool unbiased) const {
  if (cpu_fp8(*this)) return to(ScalarType::Float32).std(unbiased);
  if (fused_moment_ok(*this)) return fused_moment(*this,unbiased,true);
  if (scalar_type() == ScalarType::Float32 && platform() == Platform::CPU)  // the root is taken in double: var may exceed float range
    return to(ScalarType::Float64).var(unbiased).sqrt().to(ScalarType::Float32);
  if (scalar_type() == ScalarType::Float32 && numel() > 0) {
    return gpu_scaled_std_(*this, [this]() { return abs().amax(); }, [unbiased](const Series& v) { return v.var(unbiased); },
                           [](const Series& u) { return u; });
  }
  return var(unbiased).sqrt();
}

Series Series::std(std::int64_t dim_, bool unbiased, bool keepdim) const {
  if (cpu_fp8(*this)) return to(ScalarType::Float32).std(dim_, unbiased, keepdim);
  if (fused_moment_ok(*this) && dim()>0 && (dim_==-1 || dim_==dim()-1))
    return fused_moment(*this,unbiased,true,true,keepdim);
  if (scalar_type() == ScalarType::Float32 && platform() == Platform::CPU)
    return to(ScalarType::Float64).var(dim_, unbiased, keepdim).sqrt().to(ScalarType::Float32);
  if (scalar_type() == ScalarType::Float32 && numel() > 0) {
    return gpu_scaled_std_(*this, [=, this]() { return abs().amax(dim_, true); },
                           [=](const Series& v) { return v.var(dim_, unbiased, keepdim); },
                           [=](const Series& u) { return (keepdim || u.dim() == 0) ? u : u.squeeze(dim_); });
  }
  return var(dim_, unbiased, keepdim).sqrt();
}
Series Series::clone() const {
  if (!defined()) PLUSS_FAIL("clone: undefined");

  Series out = pluss::codem::factory::empty(sizes(), scalar_type(), platform());
  SeriesIterator it = SeriesIterator::unary(*this, out);
  it.copy_out_from_in(*this, out);
  maybe_link_unary_op_(out, *this, "clone", [](const Series& g) { return g; });
  return out;
}

Series Series::contiguous() const {
  if (!defined()) PLUSS_FAIL("contiguous: undefined");
  if (is_contiguous()) return *this;

  Series out = pluss::codem::factory::empty(sizes(), scalar_type(), platform());
  if (platform() == Platform::MPS && native::mps::supports_strided_copy(*this)) {
    native::mps::strided_copy(*this, out);
  } else {
    SeriesIterator it = SeriesIterator::unary(*this, out);
    it.copy_out_from_in(*this, out);
  }
  // Preserve reverse-mode connectivity through contiguous staging copies.
  maybe_link_unary_op_(out, *this, "contiguous", [](const Series& g) { return g; });
  return out;
}

// `device` names the CUDA device the result lives on: -1 keeps the thread's current device for a Series that comes from
// another platform, and leaves a CUDA Series where it is.
static Series transfer_platform_(const Series& self, Platform target, std::int32_t device = -1) {
  if (!self.defined()) PLUSS_FAIL("to: undefined");
  const auto src_platform = self.platform();
  if (device >= 0) {
    PLUSS_CHECK(target == Platform::CUDA, "Series::to: a device number belongs to CUDA only");
    PLUSS_CHECK(native::cuda::runtime_available(),
                std::string("Series::to(CUDA, ") + std::to_string(device) + "): CUDA runtime unavailable: " + native::cuda::runtime_error_cstr());
    PLUSS_CHECK(device < native::cuda::device_count(),
                "Series::to(CUDA, " + std::to_string(device) + "): there is no CUDA device " + std::to_string(device) +
                    "; this machine has " + std::to_string(native::cuda::device_count()));
  }
  if (src_platform == target && (device < 0 || self.device_index() == device)) {
    return self;
  }
  const bool between_devices = src_platform == Platform::CUDA && target == Platform::CUDA;
  const std::int32_t source_device = self.device_index();
  // The result is allocated on, and any kernel for the copy runs on, the device it is for.
  std::optional<native::cuda::DeviceGuard> destination;
  if (target == Platform::CUDA && native::cuda::runtime_available() && device >= 0) destination.emplace(device);

  switch (target) {
    case Platform::CPU:
      // Asking for the values on the CPU is always honoured: operations never compute on the CPU
      // behind the caller's back, but this is the caller asking. Only the explicit opt-in below forbids it.
      // A single number is a decision (a sum, a loss, a flag), not data moving to the CPU, so it is let through.
      if (src_platform == Platform::CUDA && self.numel() > 1 && native::cuda::cpu_materialization_forbidden()) {
        PLUSS_FAIL("Series::to(CPU): CUDA CPU materialization is forbidden by PLUSS_CUDA_FORBID_CPU_MATERIALIZATION=1");
      }
      break;
    case Platform::CUDA:
      if (!native::cuda::runtime_available()) {
        PLUSS_FAIL(
            std::string("Series::to(CUDA): CUDA runtime unavailable: ") +
            native::cuda::runtime_error_cstr());
      }
      break;
    case Platform::MPS:
      if (!native::mps::runtime_available()) {
        PLUSS_FAIL(
            std::string("Series::to(MPS): MPS runtime unavailable: ") +
            native::mps::runtime_error_cstr());
      }
      PLUSS_CHECK(
          self.scalar_type() != ScalarType::Float64,
          "Series::to(MPS): float64 is unsupported on MPS; cast to float32/float16/bfloat16 first");
      break;
    default:
      PLUSS_FAIL("Series::to: unsupported platform");
  }

  // The caller asked for the values elsewhere, so gathering a CUDA view on the host is not a hidden fallback.
  Series src = [&] {
    const native::cuda::HostScope scope;
    // A view is gathered by a kernel, which runs on the device of its values.
    std::optional<native::cuda::DeviceGuard> holder;
    if (src_platform == Platform::CUDA && source_device != native::cuda::current_device()) holder.emplace(source_device);
    return self.contiguous();
  }();
  Series out = pluss::codem::factory::empty(src.sizes(), src.scalar_type(), target);
  const ::pluss::detail::ResultRead explicit_transfer;  // the caller asked for the values to move
  const auto nbytes =
      static_cast<std::size_t>(src.numel()) * static_cast<std::size_t>(src.itemsize());
  if (nbytes > 0) {
    const bool src_cuda_device =
        src.storage().location() == StorageLocation::CudaDevice;
    const bool dst_cuda_device =
        out.storage().location() == StorageLocation::CudaDevice;
    bool copied = false;
    const void* from = src_cuda_device ? src.device_data_any() : std::as_const(src).raw_data();
    void* to = dst_cuda_device ? out.device_data() : out.raw_data();
    if (src_cuda_device && !dst_cuda_device && native::cuda::device_count() > 1) native::cuda::synchronize();
    if (between_devices && src.device_index() != out.device_index()) {
      // From one GPU to another: over the peer link, or not at all. Nothing is staged in host memory.
      PLUSS_CHECK(native::cuda::peer_access(out.device_index(), src.device_index()) &&
                      native::cuda::peer_access(src.device_index(), out.device_index()),
                  "Series::to(CUDA, " + std::to_string(out.device_index()) + "): device " + std::to_string(src.device_index()) +
                      " cannot reach device " + std::to_string(out.device_index()) +
                      " directly (no peer access between them), and values are never copied through the host; "
                      "use two devices that share a peer link");
      copied = native::cuda::copy_peer(to, out.device_index(), from, src.device_index(), nbytes);
    } else if (src_cuda_device && dst_cuda_device) {
      copied = native::cuda::copy_device_to_device(to, from, nbytes);
    } else if (src_cuda_device) {
      copied = native::cuda::copy_device_to_host(to, from, nbytes);
    } else if (dst_cuda_device) {
      copied = native::cuda::copy_host_to_device(to, from, nbytes);
    } else {
      std::memcpy(to, from, nbytes);
      copied = true;
    }
    if (!copied) {
      PLUSS_FAIL(
          std::string("Series::to(") + platform_name_(target) +
          "): CUDA storage transfer failed");
    }
  }
  maybe_link_transport_op_(
      out,
      self,
      std::string("to(") + std::string(platform_name_(target)) + ")");
  return out;
}

Series Series::to(Platform target) const {
  return transfer_platform_(*this, target);
}

Series Series::to(Platform target, std::int32_t device) const {
  return transfer_platform_(*this, target, device);
}

Series Series::to(Platform target, ScalarType dst) const {
  if (target == Platform::MPS) {
    PLUSS_CHECK(dst != ScalarType::Float64,
                "Series::to(MPS, float64): float64 is unsupported on MPS");
    // Moving platform before dtype would pass through an intermediate
    // MPS+Float64 state whenever the source is Float64 (e.g. a common CPU
    // Float64 -> MPS Float32 transition), tripping platform()'s own guard
    // even though this function just proved the *final* state is valid.
    // Cast first (still on the source platform, unrestricted), then move.
    return to(dst).to(target);
  }
  return to(target).to(dst);
}

Series Series::to(ScalarType dst) const {
  if (!defined()) PLUSS_FAIL("to: undefined");
  if (dst == scalar_type()) return *this;
  if (platform() == Platform::MPS) {
    PLUSS_CHECK(dst != ScalarType::Float64,
                "Series::to(float64): float64 is unsupported on MPS");
  }

  auto src = contiguous();
  Series out = pluss::codem::factory::empty(src.sizes(), dst, platform());
  const auto n = src.numel();

  if (platform() == Platform::MPS) {
    const bool supported = native::mps::supports_cast(src.scalar_type(), dst);
    if (supported) {
      native::mps::cast(src, out);
      maybe_link_transport_op_(
          out,
          *this,
          std::string("to(") + std::to_string(static_cast<int>(dst)) + ")");
      return out;
    }
    // Two-hop through float32 (e.g. integer -> complex64 / float16 / bfloat16).
    if (src.scalar_type() != ScalarType::Float32 && dst != ScalarType::Float32 &&
        native::mps::supports_cast(src.scalar_type(), ScalarType::Float32) &&
        native::mps::supports_cast(ScalarType::Float32, dst)) {
      return src.to(ScalarType::Float32).to(dst);
    }
    require_mps_native_dispatch_supported_("Series::to(dtype)");
  }

  if (platform() == Platform::CUDA && native::cuda::run_cast(src, out)) {
    maybe_link_transport_op_(
        out,
        *this,
        std::string("to(") + std::to_string(static_cast<int>(dst)) + ")");
    return out;
  }

  // A table for each FP8 encoding avoids a scalar decoding switch per lane.
  if (cpu_fp8(src) && dst == ScalarType::Float32) {
    auto expand = [&](auto tag, auto decode) {
      using T = decltype(tag);
      static const auto table = [decode] {
        std::array<float, 256> values{};
        for (unsigned i = 0; i < values.size(); ++i)
          values[i] = decode(T{static_cast<std::uint8_t>(i)});
        return values;
      }();
      const auto* in = reinterpret_cast<const T*>(std::as_const(src).raw_data());
      auto* res = reinterpret_cast<float*>(out.raw_data());
      pluss::msharp::parallel_for(0, n, 1 << 15, [&](auto first, auto last) {
        for (auto i = first; i < last; ++i) res[i] = table[in[i].x];
      });
    };
    if (src.scalar_type() == ScalarType::Float8E4M3FN)
      expand(Float8E4M3FN{}, float8e4m3fn_to_float);
    else
      expand(Float8E5M2{}, float8e5m2_to_float);
    maybe_link_transport_op_(out, *this, "to(" + std::to_string(static_cast<int>(dst)) + ")");
    return out;
  }

  // Typed fast path for the floating-point and complex pairs (the hot casts: promotion to a complex dtype for the
  // Fourier transforms, and f32 <-> f64). Complex -> real keeps the generic path below.
  {
    const auto from = src.scalar_type();
    const auto is_float = [](ScalarType t) { return t == ScalarType::Float32 || t == ScalarType::Float64; };
    const auto is_cplx = [](ScalarType t) { return t == ScalarType::Complex64 || t == ScalarType::Complex128; };
    const bool fast_pair = (is_float(from) || is_cplx(from)) && (is_float(dst) || is_cplx(dst)) &&
                           !(is_cplx(from) && is_float(dst));
    if (fast_pair) {
      const auto convert = [&](auto src_tag, auto dst_tag) {
        using S = decltype(src_tag);
        using D = decltype(dst_tag);
        const auto* in = reinterpret_cast<const S*>(src.raw_data());
        auto* res = reinterpret_cast<D*>(out.raw_data());
        pluss::msharp::parallel_for(0, n, 1 << 16, [&](std::int64_t begin, std::int64_t end) {
          for (std::int64_t i = begin; i < end; ++i) {
            if constexpr (std::is_floating_point_v<D> && std::is_floating_point_v<S>) {
              res[i] = static_cast<D>(in[i]);
            } else if constexpr (std::is_floating_point_v<D>) {
              res[i] = static_cast<D>(in[i].real());  // unreachable: complex -> real takes the generic path
            } else if constexpr (std::is_floating_point_v<S>) {
              res[i] = D(static_cast<typename D::value_type>(in[i]), 0);
            } else {
              res[i] = D(static_cast<typename D::value_type>(in[i].real()),
                         static_cast<typename D::value_type>(in[i].imag()));
            }
          }
        });
      };
      const auto with_source = [&](auto src_tag) {
        switch (dst) {
          case ScalarType::Float32: convert(src_tag, float{}); break;
          case ScalarType::Float64: convert(src_tag, double{}); break;
          case ScalarType::Complex64: convert(src_tag, Complex64{}); break;
          default: convert(src_tag, Complex128{}); break;
        }
      };
      switch (from) {
        case ScalarType::Float32: with_source(float{}); break;
        case ScalarType::Float64: with_source(double{}); break;
        case ScalarType::Complex64: with_source(Complex64{}); break;
        default: with_source(Complex128{}); break;
      }
      maybe_link_transport_op_(
          out,
          *this,
          std::string("to(") + std::to_string(static_cast<int>(dst)) + ")");
      return out;
    }
  }

  // Typed fast path for Bool, the integers and float32 / float64, with the values of the generic path below (which
  // goes through double).
  {
    const auto with_type = [](ScalarType t, auto&& use) {
      switch (t) {
        case ScalarType::Bool: use(bool{}); return true;
        case ScalarType::UInt8: use(std::uint8_t{}); return true;
        case ScalarType::UInt16: use(std::uint16_t{}); return true;
        case ScalarType::UInt32: use(std::uint32_t{}); return true;
        case ScalarType::UInt64: use(std::uint64_t{}); return true;
        case ScalarType::Int8: use(std::int8_t{}); return true;
        case ScalarType::Int16: use(std::int16_t{}); return true;
        case ScalarType::Int32: use(std::int32_t{}); return true;
        case ScalarType::Int64: use(std::int64_t{}); return true;
        case ScalarType::Float32: use(float{}); return true;
        case ScalarType::Float64: use(double{}); return true;
        default: return false;
      }
    };
    bool done = false;
    with_type(src.scalar_type(), [&](auto src_tag) {
      with_type(dst, [&](auto dst_tag) {
        using S = decltype(src_tag);
        using D = decltype(dst_tag);
        // A Bool is stored as a byte holding zero or not.
        using Stored = std::conditional_t<std::is_same_v<S, bool>, std::uint8_t, S>;
        using Written = std::conditional_t<std::is_same_v<D, bool>, std::uint8_t, D>;
        const auto* in = reinterpret_cast<const Stored*>(std::as_const(src).raw_data());
        auto* res = reinterpret_cast<Written*>(out.raw_data());
        pluss::msharp::parallel_for(0, n, 1 << 16, [&](std::int64_t begin, std::int64_t end) {
          for (std::int64_t i = begin; i < end; ++i) {
            if constexpr (std::is_same_v<D, bool>) {
              res[i] = in[i] != Stored(0) ? 1 : 0;
            } else if constexpr (std::is_same_v<S, bool>) {
              res[i] = static_cast<Written>(in[i] != 0 ? 1 : 0);
            } else if constexpr (std::is_integral_v<Stored> && std::is_integral_v<Written>) {
              // direct: exact above 2^53, and wraps as two's complement on every machine (through double it would not)
              res[i] = static_cast<Written>(in[i]);
            } else if constexpr (sizeof(S) <= 2 && std::is_floating_point_v<D>) {
              res[i] = static_cast<Written>(in[i]);  // exact either way, and faster without the detour
            } else {
              res[i] = static_cast<Written>(static_cast<double>(in[i]));
            }
          }
        });
        done = true;
      });
    });
    if (done) {
      maybe_link_transport_op_(
          out,
          *this,
          std::string("to(") + std::to_string(static_cast<int>(dst)) + ")");
      return out;
    }
  }

  auto store_bool = [&](std::int64_t i, bool v) {
    reinterpret_cast<std::uint8_t*>(out.raw_data())[i] = v ? 1 : 0;
  };

  auto load_as_f64 = [&](ScalarType st, std::int64_t i) -> double {
    switch (st) {
      case ScalarType::Bool: return reinterpret_cast<const std::uint8_t*>(src.raw_data())[i] ? 1.0 : 0.0;
      case ScalarType::UInt8: return reinterpret_cast<const std::uint8_t*>(src.raw_data())[i];
      case ScalarType::UInt16: return reinterpret_cast<const std::uint16_t*>(src.raw_data())[i];
      case ScalarType::UInt32: return reinterpret_cast<const std::uint32_t*>(src.raw_data())[i];
      case ScalarType::UInt64: return static_cast<double>(reinterpret_cast<const std::uint64_t*>(src.raw_data())[i]);
      case ScalarType::Int8: return reinterpret_cast<const std::int8_t*>(src.raw_data())[i];
      case ScalarType::Int16: return reinterpret_cast<const std::int16_t*>(src.raw_data())[i];
      case ScalarType::Int32: return reinterpret_cast<const std::int32_t*>(src.raw_data())[i];
      case ScalarType::Int64: return static_cast<double>(reinterpret_cast<const std::int64_t*>(src.raw_data())[i]);
      case ScalarType::Float16: return float16_to_float(reinterpret_cast<const Float16*>(src.raw_data())[i]);
      case ScalarType::BFloat16: return bfloat16_to_float(reinterpret_cast<const BFloat16*>(src.raw_data())[i]);
      case ScalarType::Float8E4M3FN: return float8e4m3fn_to_float(reinterpret_cast<const Float8E4M3FN*>(src.raw_data())[i]);
      case ScalarType::Float8E5M2: return float8e5m2_to_float(reinterpret_cast<const Float8E5M2*>(src.raw_data())[i]);
      case ScalarType::Float32: return reinterpret_cast<const float*>(src.raw_data())[i];
      case ScalarType::Float64: return reinterpret_cast<const double*>(src.raw_data())[i];
      case ScalarType::Complex64:
        return static_cast<double>(reinterpret_cast<const Complex64*>(src.raw_data())[i].real());
      case ScalarType::Complex128:
        return reinterpret_cast<const Complex128*>(src.raw_data())[i].real();
      default: PLUSS_FAIL("to: unsupported source dtype"); return 0.0;
    }
  };

  auto store_from_f64 = [&](ScalarType st, std::int64_t i, double v) {
    switch (st) {
      case ScalarType::Bool: store_bool(i, v != 0.0); return;
      case ScalarType::UInt8: reinterpret_cast<std::uint8_t*>(out.raw_data())[i] = static_cast<std::uint8_t>(v); return;
      case ScalarType::UInt16: reinterpret_cast<std::uint16_t*>(out.raw_data())[i] = static_cast<std::uint16_t>(v); return;
      case ScalarType::UInt32: reinterpret_cast<std::uint32_t*>(out.raw_data())[i] = static_cast<std::uint32_t>(v); return;
      case ScalarType::UInt64: reinterpret_cast<std::uint64_t*>(out.raw_data())[i] = static_cast<std::uint64_t>(v); return;
      case ScalarType::Int8: reinterpret_cast<std::int8_t*>(out.raw_data())[i] = static_cast<std::int8_t>(v); return;
      case ScalarType::Int16: reinterpret_cast<std::int16_t*>(out.raw_data())[i] = static_cast<std::int16_t>(v); return;
      case ScalarType::Int32: reinterpret_cast<std::int32_t*>(out.raw_data())[i] = static_cast<std::int32_t>(v); return;
      case ScalarType::Int64: reinterpret_cast<std::int64_t*>(out.raw_data())[i] = static_cast<std::int64_t>(v); return;
      case ScalarType::Float16: reinterpret_cast<Float16*>(out.raw_data())[i] = float16_from_float(static_cast<float>(v)); return;
      case ScalarType::BFloat16: reinterpret_cast<BFloat16*>(out.raw_data())[i] = bfloat16_from_float(static_cast<float>(v)); return;
      case ScalarType::Float8E4M3FN: reinterpret_cast<Float8E4M3FN*>(out.raw_data())[i] = float8e4m3fn_from_float(static_cast<float>(v)); return;
      case ScalarType::Float8E5M2: reinterpret_cast<Float8E5M2*>(out.raw_data())[i] = float8e5m2_from_float(static_cast<float>(v)); return;
      case ScalarType::Float32: reinterpret_cast<float*>(out.raw_data())[i] = static_cast<float>(v); return;
      case ScalarType::Float64: reinterpret_cast<double*>(out.raw_data())[i] = v; return;
      case ScalarType::Complex64:
        reinterpret_cast<Complex64*>(out.raw_data())[i] = Complex64(static_cast<float>(v), 0.0f);
        return;
      case ScalarType::Complex128:
        reinterpret_cast<Complex128*>(out.raw_data())[i] = Complex128(v, 0.0);
        return;
      default: PLUSS_FAIL("to: unsupported destination dtype"); return;
    }
  };

  // Complex -> complex must carry both components; the f64 pipeline below is
  // real-only (load_as_f64 reads .real()) and would silently drop the
  // imaginary part on a Complex64 <-> Complex128 cast.
  if (dtype_of(src.scalar_type()).is_complex() && dtype_of(dst).is_complex()) {
    const bool src128 = src.scalar_type() == ScalarType::Complex128;
    const bool dst128 = dst == ScalarType::Complex128;
    for (std::int64_t i = 0; i < n; ++i) {
      double re, im;
      if (src128) {
        const auto& c = reinterpret_cast<const Complex128*>(src.raw_data())[i];
        re = c.real();
        im = c.imag();
      } else {
        const auto& c = reinterpret_cast<const Complex64*>(src.raw_data())[i];
        re = static_cast<double>(c.real());
        im = static_cast<double>(c.imag());
      }
      if (dst128) {
        reinterpret_cast<Complex128*>(out.raw_data())[i] = Complex128(re, im);
      } else {
        reinterpret_cast<Complex64*>(out.raw_data())[i] =
            Complex64(static_cast<float>(re), static_cast<float>(im));
      }
    }
    maybe_link_transport_op_(
        out,
        *this,
        std::string("to(") + std::to_string(static_cast<int>(dst)) + ")");
    return out;
  }

  for (std::int64_t i=0; i<n; ++i) {
    const double v = load_as_f64(src.scalar_type(), i);
    store_from_f64(dst, i, v);
  }
  maybe_link_transport_op_(
      out,
      *this,
      std::string("to(") + std::to_string(static_cast<int>(dst)) + ")");
  return out;
}

Series Series::select(std::int64_t dim, std::int64_t index) const {
  if (!defined()) PLUSS_FAIL("select: undefined");
  const auto nd = this->dim();
  PLUSS_CHECK(nd > 0, "select: cannot be applied to a 0-dim Series");
  if (dim < 0) dim += nd;
  PLUSS_CHECK(dim >= 0 && dim < nd, "select: dim out of range");  auto sizes_v = std::vector<std::int64_t>(sizes().begin(), sizes().end());
  auto strides_v = std::vector<std::int64_t>(strides().begin(), strides().end());
  const auto size_dim = sizes_v[static_cast<std::size_t>(dim)];
  if (index < 0) index += size_dim;
  if (index < 0 || index >= size_dim) PLUSS_FAIL("select: index out of range");
  // Remove dimension, adjust offset
  const auto offset_add = index * strides_v[static_cast<std::size_t>(dim)];
  sizes_v.erase(sizes_v.begin() + dim);
  strides_v.erase(strides_v.begin() + dim);

  auto impl = pluss::msharp::make_intrusive<SeriesImpl>(
      impl_->storage(),
      impl_->storage_offset_elems() + offset_add,
      std::move(sizes_v),
      std::move(strides_v),
      scalar_type(),
      platform());
  Series out = ops_internal::SeriesFactoryAccess::wrap(std::move(impl));

  maybe_link_unary_op_(
      out,
      *this,
      "select",
      [input = *this, selected = series_tape::SavedOutput(out), dim, index](const Series& out_sens) {
        Series sens = out_sens;
        if (!same_shape_(sens, selected)) {
          sens = reduce_broadcasted_sensitivity_to_like_(sens, selected, "select");
        }
        if (sens.scalar_type() != input.scalar_type()) sens = sens.to(input.scalar_type());
        if (sens.platform() != input.platform()) sens = sens.to(input.platform());
        Series grad = pluss::codem::factory::zeros(input.sizes(), input.scalar_type()).to(input.platform());
        Series sens_expanded = sens.unsqueeze(dim);
        Series idx = pluss::codem::factory::full(sens_expanded.sizes(), static_cast<double>(index), ScalarType::Int64).to(input.platform());
        return ops_internal::scatter(grad, dim, idx, sens_expanded);
      });
  maybe_link_alias_lineage_(out, *this, "select");
  return out;
}

Series Series::slice(
    std::int64_t dim,
    std::int64_t start,
    std::int64_t end,
    std::int64_t step) const {
  PLUSS_CHECK(defined(), "Series::slice: undefined Series");
  const std::int64_t ndim = this->dim();
  std::int64_t d = dim;
  if (d < 0) d += ndim;
  PLUSS_CHECK(d >= 0 && d < ndim, "Series::slice: dim out of range");
  PLUSS_CHECK(step != 0, "Series::slice: step must be non-zero");

  const std::int64_t n = size(d);
  auto normalize_bound = [n](std::int64_t v, bool is_end) -> std::int64_t {
    if (v == std::numeric_limits<std::int64_t>::max()) return is_end ? n : 0;
    if (v < 0) v += n;
    if (v < 0) return 0;
    if (v > n) return n;
    return v;
  };

  const std::int64_t s = normalize_bound(start, false);
  const std::int64_t e = normalize_bound(end, true);

  PLUSS_CHECK(step > 0,
              "Series::slice: negative-step slices are not supported by this cheap view helper");

  const std::int64_t len = (e <= s) ? 0 : (1 + (e - 1 - s) / step);

  const auto size_view = sizes();
  const auto stride_view = strides();
  std::vector<std::int64_t> out_sizes(size_view.begin(), size_view.end());
  std::vector<std::int64_t> out_strides(stride_view.begin(), stride_view.end());

  const std::size_t ud = static_cast<std::size_t>(d);
  const std::int64_t base_stride = out_strides[ud];
  out_sizes[ud] = len;
  out_strides[ud] = base_stride * step;

  const std::int64_t base_off_elems =
      storage_offset() / std::max<std::int64_t>(1, itemsize());
  const std::int64_t view_off_elems = base_off_elems + s * base_stride;

  Series out = pluss::codem::factory::from_storage(
      storage(),
      view_off_elems,
      out_sizes,
      out_strides,
      scalar_type(),
      platform());

  maybe_link_unary_op_(
      out,
      *this,
      "slice",
      [input = *this,
       d,
       s,
       step,
       len](const Series& out_sens) {
        Series sens = out_sens;
        if (sens.scalar_type() != input.scalar_type()) sens = sens.to(input.scalar_type());
        if (sens.platform() != input.platform()) sens = sens.to(input.platform());

        Series grad = pluss::codem::factory::zeros(input.sizes(), input.scalar_type()).to(input.platform());
        if (sens.numel() == 0) return grad;

        std::vector<std::int64_t> ids;
        ids.reserve(static_cast<std::size_t>(len));
        for (std::int64_t i = 0; i < len; ++i) {
          ids.push_back(s + i * step);
        }
        Series idx = i64_index_vector_on_(ids, input.platform());
        std::vector<std::int64_t> idx_shape(static_cast<std::size_t>(input.dim()), 1);
        idx_shape[static_cast<std::size_t>(d)] = len;
        idx = idx.reshape(idx_shape).expand(sens.sizes(), true);
        return ops_internal::scatter(grad, d, idx, sens);
      });
  maybe_link_alias_lineage_(out, *this, "slice");
  return out;
}

static void ensure_writable_(Series& self) {
  if (!self.defined()) PLUSS_FAIL("inplace: undefined");
}

static void copy_into_existing_(Series& dst, const Series& src) {
  PLUSS_CHECK(dst.defined() && src.defined(), "inplace copy: undefined");
  require_same_platform(dst, src, "inplace copy");
  PLUSS_CHECK(dst.scalar_type() == src.scalar_type(), "inplace copy: dtype mismatch");
  PLUSS_CHECK(dst.sizes().size() == src.sizes().size(), "inplace copy: rank mismatch");
  for (std::size_t i = 0; i < dst.sizes().size(); ++i) {
    PLUSS_CHECK(dst.sizes()[i] == src.sizes()[i], "inplace copy: shape mismatch");
  }
  if (dst.platform() != Platform::MPS && dst.is_contiguous() && src.is_contiguous() && dst.numel() == src.numel() &&
      dst.itemsize() == src.itemsize()) {
    const auto nbytes = static_cast<std::size_t>(dst.numel()) * static_cast<std::size_t>(dst.itemsize());
    if (nbytes > 0) {
      std::memcpy(dst.raw_mutable_data(), src.raw_data(), nbytes);
    }
    return;
  }
  SeriesIterator it = SeriesIterator::unary(src, dst);
  it.copy_out_from_in(src, dst);
}

static Series expand_to_self_(const Series& rhs, const Series& self) {
  // If shapes match, ok
  if (std::vector<std::int64_t>(rhs.sizes().begin(), rhs.sizes().end()) ==
      std::vector<std::int64_t>(self.sizes().begin(), self.sizes().end())) {
    return rhs;
  }
  // Allow broadcast via expand if rhs can expand to self sizes
  return rhs.expand(self.sizes(), /*implicit=*/true);
}

static Series& finish_direct_inplace_value_op_(Series& self) {
  if (self.defined()) {
    self.storage().bump_version();
  }
  return self;
}

// Write the result of a direct in-place (`x.op_()`) value op back into `self`.
// When `value` matches `self`'s shape, dtype, and platform -- the case for every
// `_`-suffixed op that does not change the tensor's type or geometry -- the
// write goes through the public `copy_()` dispatch (same op every other
// in-place method on this surface already uses for its write-back) so a
// tracked, non-leaf `self` gets its tape state correctly rebound to the
// just-computed `value`'s source link instead of silently losing gradient
// flow to whatever `value` depended on. Only a genuine shape/dtype/platform
// change (e.g. `isnan_` producing Bool) rebinds `self` to a fresh buffer --
// never differentiable, so no tape rebinding is needed there.
static Series& assign_direct_inplace_(Series& self, const Series& value) {
  if (self.defined() && value.defined() &&
      self.platform() == value.platform() &&
      self.scalar_type() == value.scalar_type() &&
      self.is_same_size(value)) {
    return self.copy_(value);
  }
  self = value;
  return finish_direct_inplace_value_op_(self);
}

Series& Series::add_(const Series& rhs, double alpha) {
  ensure_writable_(*this);
  require_same_platform(*this, rhs, "add_");
  Series b = expand_to_self_(rhs, *this).to(scalar_type());
  if (alpha != 1.0) {
    b = b.mul(alpha).to(scalar_type());
  }
  Series out = ops_internal::add(*this, b);
  return copy_(out);
}

Series& Series::add_(const Series& other, double alpha, const Series& out) {
  // The generated signature provides an 'out' argument that is const; treat it as
  // an aliasing hint and validate if possible.
  if (out.defined()) {
    PLUSS_CHECK(out.unsafe_impl() == this->unsafe_impl(), "add_: 'out' must alias self");
  }
  return add_(other, alpha);
}

Series& Series::add_(double other, double alpha) {
  // Promote scalar to Series and delegate.
  const std::array<std::int64_t, 1> one{1};
  auto s = pluss::codem::factory::full(std::span<const std::int64_t>(one.data(), one.size()), other, scalar_type()).to(platform());
  auto fn = static_cast<Series&(Series::*)(const Series&, double)>(&Series::add_);
  return (this->*fn)(s, alpha);
}

Series& Series::sub_(const Series& rhs, double alpha) {
  ensure_writable_(*this);
  require_same_platform(*this, rhs, "sub_");
  Series b = expand_to_self_(rhs, *this).to(scalar_type());
  if (alpha != 1.0) {
    b = b.mul(alpha).to(scalar_type());
  }
  Series out = ops_internal::sub(*this, b);
  return copy_(out);
}

Series& Series::sub_(const Series& other, double alpha, const Series& out) {
  if (out.defined()) {
    PLUSS_CHECK(out.unsafe_impl() == this->unsafe_impl(), "sub_: 'out' must alias self");
  }
  return sub_(other, alpha);
}

Series& Series::sub_(double other, double alpha) {
  const std::array<std::int64_t, 1> one{1};
  auto s = pluss::codem::factory::full(std::span<const std::int64_t>(one.data(), one.size()), other, scalar_type()).to(platform());
  auto fn = static_cast<Series&(Series::*)(const Series&, double)>(&Series::sub_);
  return (this->*fn)(s, alpha);
}

Series& Series::mul_(const Series& rhs) {
  ensure_writable_(*this);
  require_same_platform(*this, rhs, "mul_");
  auto b = expand_to_self_(rhs, *this).to(scalar_type());
  Series out = ops_internal::mul(*this, b);
  return copy_(out);
}

Series& Series::div_(const Series& rhs) {
  ensure_writable_(*this);
  require_same_platform(*this, rhs, "div_");
  auto b = expand_to_self_(rhs, *this).to(scalar_type());
  Series out = ops_internal::div(*this, b);
  return copy_(out);
}

static Series bitwise_binary_(
    const Series& a,
    const Series& b,
    void(*fn)(const Series&, const Series&, const Series&),
    std::string_view op_name) {
  require_same_platform(a, b, "bitwise op");
  auto cpu_route = [&]() -> Series {
    auto shape = SeriesIterator::broadcast_shape(a.sizes(), b.sizes());
    Series out = pluss::codem::factory::empty(shape, a.scalar_type(), a.platform());
    fn(a.expand(out.sizes()), b.expand(out.sizes()), out);
    return out;
  };
  if (a.platform() == Platform::CUDA) {
    const bool native_enabled = native::cuda::native_bitwise_enabled();
    const bool native_strict = native::cuda::native_bitwise_strict();
    const bool route_supported = native::cuda::supports_bitwise_binary(a, b);
    return cuda_device_or_bridge_(
        op_name,
        [&]() -> Series {
          const std::string_view name(op_name);
          const auto op = name == "bitwise_and"  ? native::cuda::BitwiseOp::And
                          : name == "bitwise_or" ? native::cuda::BitwiseOp::Or
                                                 : native::cuda::BitwiseOp::Xor;
          if (name != "bitwise_and" && name != "bitwise_or" && name != "bitwise_xor") return pluss::series::undefined();
          Series r = pluss::codem::factory::empty(SeriesIterator::broadcast_shape(a.sizes(), b.sizes()), a.scalar_type(),
                                                  Platform::CUDA);
          return native::cuda::run_bitwise(op, a, b, r) ? r : pluss::series::undefined();
        },
        cpu_route);
  }
  require_backend_dispatch_supported_(a.platform(), op_name);
  return cpu_route();
}

enum class MpsBitwiseOp : std::uint8_t { And, Or, Xor };

static bool is_integral_or_bool_dtype_(ScalarType dt) noexcept {
  switch (dt) {
    case ScalarType::Bool:
    case ScalarType::Int8:
    case ScalarType::Int16:
    case ScalarType::Int32:
    case ScalarType::Int64:
    case ScalarType::UInt8:
    case ScalarType::UInt16:
    case ScalarType::UInt32:
    case ScalarType::UInt64:
      return true;
    default:
      return false;
  }
}

static bool mps_take_put_exact_f32_roundtrip_dtype_(ScalarType dtype) noexcept {
  switch (dtype) {
    case ScalarType::Float32:
    case ScalarType::Float16:
    case ScalarType::BFloat16:
    case ScalarType::Bool:
    case ScalarType::Int8:
    case ScalarType::UInt8:
    case ScalarType::Int16:
    case ScalarType::UInt16:
      return true;
    default:
      return false;
  }
}

static bool mps_take_fast_path_supported_(const Series& self, const Series& index) noexcept {
  if (!self.defined() || !index.defined()) return false;
  if (self.platform() != Platform::MPS || index.platform() != Platform::MPS) return false;
  if (index.scalar_type() != ScalarType::Int64) return false;
  if (native::mps::supports_gather(self.scalar_type(), ScalarType::Int64)) return true;
  const bool supports_f32 = native::mps::supports_gather(ScalarType::Float32, ScalarType::Int64);
  const bool cast_lane =
      supports_f32 &&
      mps_take_put_exact_f32_roundtrip_dtype_(self.scalar_type()) &&
      native::mps::supports_cast(self.scalar_type(), ScalarType::Float32) &&
      native::mps::supports_cast(ScalarType::Float32, self.scalar_type());
  return cast_lane;
}

static bool mps_put_fast_path_supported_(
    const Series& self,
    const Series& index,
    const Series& source,
    bool accumulate) noexcept {
  if (!self.defined() || !index.defined() || !source.defined()) return false;
  if (self.platform() != Platform::MPS || index.platform() != Platform::MPS || source.platform() != Platform::MPS) {
    return false;
  }
  if (index.scalar_type() != ScalarType::Int64) return false;

  const bool source_shape_ok = source.numel() == 1 || source.numel() == index.numel();
  if (!source_shape_ok) return false;

  const bool direct_set = native::mps::supports_scatter(self.scalar_type(), ScalarType::Int64, self.scalar_type());
  const bool direct_reduce =
      !accumulate || native::mps::supports_scatter_reduce(self.scalar_type(), ScalarType::Int64, self.scalar_type());
  const bool source_direct_cast =
      source.scalar_type() == self.scalar_type() ||
      native::mps::supports_cast(source.scalar_type(), self.scalar_type());
  if (direct_set && direct_reduce && source_direct_cast) {
    return true;
  }

  const bool supports_f32_set =
      native::mps::supports_scatter(ScalarType::Float32, ScalarType::Int64, ScalarType::Float32);
  const bool f32_roundtrip =
      mps_take_put_exact_f32_roundtrip_dtype_(self.scalar_type()) &&
      native::mps::supports_cast(self.scalar_type(), ScalarType::Float32) &&
      native::mps::supports_cast(ScalarType::Float32, self.scalar_type());
  const bool source_f32_cast =
      source.scalar_type() == ScalarType::Float32 ||
      mps_take_put_exact_f32_roundtrip_dtype_(source.scalar_type()) ||
      native::mps::supports_cast(source.scalar_type(), ScalarType::Float32);
  return supports_f32_set && !accumulate && f32_roundtrip && source_f32_cast;
}


static Series bitwise_binary_mps_(const Series& a, const Series& b, MpsBitwiseOp op) {
  require_same_platform(a, b, "bitwise op");
  PLUSS_CHECK(
      is_integral_or_bool_dtype_(a.scalar_type()) && is_integral_or_bool_dtype_(b.scalar_type()),
      "bitwise op: expected integral/bool inputs");
  const auto out_dt = promote_types(a.scalar_type(), b.scalar_type());
  PLUSS_CHECK(is_integral_or_bool_dtype_(out_dt), "bitwise op: unsupported promoted dtype");

  const auto shape = SeriesIterator::broadcast_shape(a.sizes(), b.sizes());
  // Copy only what the kernel cannot read as it is: another shape, another type, or strided values.
  const auto ready = [&](const Series& s) {
    Series r = std::equal(s.sizes().begin(), s.sizes().end(), shape.begin(), shape.end()) ? s : s.expand(shape, true);
    if (r.scalar_type() != ScalarType::Int64) r = r.to(ScalarType::Int64);
    return r.is_contiguous() ? r : r.contiguous();
  };
  const Series aa = ready(a);
  const Series bb = ready(b);
  Series out_i64 = pluss::codem::factory::empty(shape, ScalarType::Int64, a.platform());

  native::mps::bitwise(op == MpsBitwiseOp::And ? "bitand" : op == MpsBitwiseOp::Or ? "bitor" : "bitxor", aa, bb, out_i64);

  if (out_dt == ScalarType::Int64) return out_i64;
  if (out_dt == ScalarType::Bool) return out_i64.ne(0.0);
  return out_i64.to(out_dt);
}

static Series bitwise_not_mps_(const Series& a) {
  PLUSS_CHECK(is_integral_or_bool_dtype_(a.scalar_type()), "bitwise_not: expected integral/bool input");
  if (a.scalar_type() == ScalarType::Bool) {
    return ops_internal::logical_not(a);
  }
  const Series ai = a.to(ScalarType::Int64).contiguous();
  Series out_i = pluss::codem::factory::empty(ai.sizes(), ScalarType::Int64, a.platform());
  native::mps::bitwise("bitnot", ai, ai, out_i);
  return (a.scalar_type() == ScalarType::Int64) ? out_i : out_i.to(a.scalar_type());
}

static Series as_bool(const Series& x) {
  if (x.scalar_type() == ScalarType::Bool) return x;
  return x.to(ScalarType::Bool);
}

Series Series::bitwise_and(const Series& rhs) const {
  if (platform() == Platform::MPS) {
    require_same_platform(*this, rhs, "bitwise_and");
    if (scalar_type() == ScalarType::Bool && rhs.scalar_type() == ScalarType::Bool) {
      return ops_internal::logical_and(*this, rhs);
    }
    return bitwise_binary_mps_(*this, rhs, MpsBitwiseOp::And);
  }
  return bitwise_binary_(*this, rhs, native::cpu::bitwise_and, "bitwise_and");
}
Series Series::bitwise_or(const Series& rhs) const {
  if (platform() == Platform::MPS) {
    require_same_platform(*this, rhs, "bitwise_or");
    if (scalar_type() == ScalarType::Bool && rhs.scalar_type() == ScalarType::Bool) {
      return ops_internal::logical_or(*this, rhs);
    }
    return bitwise_binary_mps_(*this, rhs, MpsBitwiseOp::Or);
  }
  return bitwise_binary_(*this, rhs, native::cpu::bitwise_or, "bitwise_or");
}
Series Series::bitwise_xor(const Series& rhs) const {
  if (platform() == Platform::MPS) {
    require_same_platform(*this, rhs, "bitwise_xor");
    if (scalar_type() == ScalarType::Bool && rhs.scalar_type() == ScalarType::Bool) {
      return ops_internal::logical_xor(*this, rhs);
    }
    return bitwise_binary_mps_(*this, rhs, MpsBitwiseOp::Xor);
  }
  return bitwise_binary_(*this, rhs, native::cpu::bitwise_xor, "bitwise_xor");
}

Series Series::bitwise_not() const {
  if (platform() == Platform::MPS) {
    return bitwise_not_mps_(*this);
  }
  auto cpu_route = [&]() -> Series {
    Series out = pluss::codem::factory::empty(sizes(), scalar_type(), platform());
    native::cpu::bitwise_not(*this, out);
    return out;
  };
  if (platform() == Platform::CUDA) {
    const bool native_enabled = native::cuda::native_bitwise_enabled();
    const bool native_strict = native::cuda::native_bitwise_strict();
    const bool route_supported = native::cuda::supports_bitwise_unary(*this);
    return cuda_device_or_bridge_(
        "bitwise_not",
        [&]() -> Series {
          Series r = pluss::codem::factory::empty(sizes(), scalar_type(), Platform::CUDA);
          return native::cuda::run_bitwise(native::cuda::BitwiseOp::Not, *this, *this, r) ? r : pluss::series::undefined();
        },
        cpu_route);
  }
  require_backend_dispatch_supported_(platform(), "bitwise_not");
  return cpu_route();
}

Series Series::logical_and(const Series& rhs) const { return as_bool(*this).bitwise_and(as_bool(rhs)); }
Series Series::logical_or(const Series& rhs) const { return as_bool(*this).bitwise_or(as_bool(rhs)); }
Series Series::logical_xor(const Series& rhs) const { return as_bool(*this).bitwise_xor(as_bool(rhs)); }
Series Series::logical_not() const { return as_bool(*this).bitwise_not(); }

Series Series::exp() const { return ops_internal::exp(*this); }

Series Series::affine_exp(double scale,double bias) const {
  PLUSS_CHECK(defined(),"affine_exp: undefined input");
  // Keep existing promotion, device and gradient rules outside the fast path.
  if (platform()!=Platform::CPU || !is_contiguous() || numel()<8 ||
      (scalar_type()!=ScalarType::Float32 && scalar_type()!=ScalarType::Float64) ||
      series_tape::tracks_slope(*this))
    return (*this*scale+bias).exp();
  auto out=factory::empty(sizes(),scalar_type(),platform());
  native::cpu::affine_exp(*this,out,scale,bias);
  return out;
}
Series Series::log() const { return ops_internal::log(*this); }
Series Series::sqrt() const { return ops_internal::sqrt(*this); }
Series Series::sin() const { return ops_internal::sin(*this); }
Series Series::cos() const { return ops_internal::cos(*this); }
Series Series::tanh() const { return ops_internal::tanh(*this); }

Series& Series::exp_() { return assign_direct_inplace_(*this, exp()); }
Series& Series::log_() { return assign_direct_inplace_(*this, log()); }
Series& Series::sqrt_() { return assign_direct_inplace_(*this, sqrt()); }
Series& Series::abs2_() { return assign_direct_inplace_(*this, abs2()); }
Series& Series::sin_() { return assign_direct_inplace_(*this, sin()); }
Series& Series::cos_() { return assign_direct_inplace_(*this, cos()); }
Series& Series::tanh_() { return assign_direct_inplace_(*this, tanh()); }

Series Series::unite(pluss::msharp::RangeView::Of<Series> others, std::int64_t dim, bool strict_dtype) const {
  for (const auto& t : others) {
    require_same_platform(*this, t, "unite");
  }

  std::vector<Series> xs;
  xs.reserve(others.size() + 1);
  xs.push_back(*this);
  for (const auto& t : others) xs.push_back(t);

  if (strict_dtype) {
    const ScalarType ref = xs.front().scalar_type();
    for (const auto& x : xs) {
      PLUSS_CHECK(
          x.scalar_type() == ref,
          "unite: dtype mismatch (set strict_dtype=false to enable promotion/coercion)");
    }
  } else {
    ScalarType promoted = xs.front().scalar_type();
    for (std::size_t i = 1; i < xs.size(); ++i) {
      promoted = promote_types(promoted, xs[i].scalar_type());
    }
    for (auto& x : xs) {
      if (x.scalar_type() != promoted) {
        x = x.to(promoted);
      }
    }
  }

  Series out = pluss::series::undefined();
  if (platform() == Platform::MPS) {
    const auto nd = this->dim();
    if (dim < 0) dim += nd;
    PLUSS_CHECK(dim >= 0 && dim < nd, "unite: dim out of range");
    out = ops_internal::mps_cat_along_dim_(xs, dim, "unite");
  } else if (platform() == Platform::CUDA) {
    auto cpu_route = [&]() -> Series {
      return native::cpu::cat(xs, dim);
    };
    const bool native_enabled = native::cuda::native_compose_enabled();
    const bool native_strict = native::cuda::native_compose_strict();
    const bool route_supported = native::cuda::supports_unite_compose(*this, others, dim);
    out = cuda_device_or_bridge_(
        "unite",
        [&]() -> Series {
          std::vector<std::int64_t> shape(xs.front().sizes().begin(), xs.front().sizes().end());
          const std::int64_t at = dim < 0 ? dim + static_cast<std::int64_t>(shape.size()) : dim;
          if (at < 0 || at >= static_cast<std::int64_t>(shape.size())) return pluss::series::undefined();
          shape[at] = 0;
          for (const Series& x : xs) {
            if (x.dim() != xs.front().dim()) return pluss::series::undefined();
            for (std::int64_t d = 0; d < x.dim(); ++d) {
              if (d != at && x.sizes()[d] != shape[d]) return pluss::series::undefined();
            }
            shape[at] += x.sizes()[at];
          }
          Series r = pluss::codem::factory::empty(shape, xs.front().scalar_type(), Platform::CUDA);
          return native::cuda::run_cat(xs, at, r) ? r : pluss::series::undefined();
        },
        cpu_route);
  } else {
    require_backend_dispatch_supported_(platform(), "unite");
    out = native::cpu::cat(xs, dim);
  }

  if (series_tape::recording_enabled()) {
    std::vector<Series> parents;
    parents.reserve(others.size() + 1);
    parents.push_back(*this);
    parents.insert(parents.end(), others.begin(), others.end());
    bool any_track = false;
    for (const auto& p : parents) {
      if (series_tape::tracks_slope(p)) {
        any_track = true;
        break;
      }
    }
    if (any_track) {
      const auto nd = dim + (dim < 0 ? this->dim() : 0);
      auto link = std::make_shared<series_tape::SourceLink>();
      link->op_name = "unite";
      link->parents = parents;
      link->higher_order_support = series_tape::HigherOrderSupport::Traceable;
      link->propagate = [parents, nd](const Series& out_sens) {
        std::int64_t offset = 0;
        for (const Series& p : parents) {
          if (!series_tape::tracks_slope(p)) {
            offset += p.sizes()[static_cast<std::size_t>(nd)];
            continue;
          }
          const std::int64_t width = p.sizes()[static_cast<std::size_t>(nd)];
          std::vector<std::int64_t> idx_vec(static_cast<std::size_t>(width));
          for (std::int64_t i = 0; i < width; ++i) idx_vec[static_cast<std::size_t>(i)] = offset + i;
          const Series idx = i64_index_vector_on_(
              std::span<const std::int64_t>(idx_vec.data(), idx_vec.size()),
              out_sens.platform());
          Series g = out_sens.index_select(nd, idx);
          if (g.scalar_type() != p.scalar_type()) g = g.to(p.scalar_type());
          series_tape::accumulate_sensitivity(p, g);
          offset += width;
        }
      };
      series_tape::bind_source_link(out, std::move(link));
    }
  }
  return out;
}

Series Series::pile(pluss::msharp::RangeView::Of<Series> others, std::int64_t dim) const {
  for (const auto& t : others) {
    require_same_platform(*this, t, "pile");
  }
  Series out = pluss::series::undefined();
  if (platform() == Platform::MPS) {
    const auto nd = this->dim() + 1;
    if (dim < 0) dim += nd;
    PLUSS_CHECK(dim >= 0 && dim < nd, "pile: dim out of range");
    std::vector<Series> xs;
    xs.reserve(others.size() + 1);
    xs.push_back(this->unsqueeze(dim).contiguous());
    for (const auto& t : others) xs.push_back(t.unsqueeze(dim).contiguous());
    out = ops_internal::mps_cat_along_dim_(xs, dim, "pile");
  } else if (platform() == Platform::CUDA) {
    auto cpu_route = [&]() -> Series {
      std::vector<Series> xs;
      xs.reserve(others.size() + 1);
      xs.push_back(*this);
      for (const auto& t : others) xs.push_back(t);
      return native::cpu::stack(xs, dim);
    };
    const bool native_enabled = native::cuda::native_compose_enabled();
    const bool native_strict = native::cuda::native_compose_strict();
    const bool route_supported = native::cuda::supports_pile_compose(*this, others, dim);
    out = cuda_device_or_bridge_(
        "pile",
        [&]() -> Series {
          std::vector<Series> parts{*this};
          parts.insert(parts.end(), others.begin(), others.end());
          std::vector<std::int64_t> shape(sizes().begin(), sizes().end());
          const std::int64_t at = dim < 0 ? dim + static_cast<std::int64_t>(shape.size()) + 1 : dim;
          if (at < 0 || at > static_cast<std::int64_t>(shape.size())) return pluss::series::undefined();
          for (const Series& x : parts) {
            if (x.dim() != this->dim() || !std::equal(x.sizes().begin(), x.sizes().end(), shape.begin())) {
              return pluss::series::undefined();
            }
          }
          shape.insert(shape.begin() + at, static_cast<std::int64_t>(parts.size()));
          Series r = pluss::codem::factory::empty(shape, scalar_type(), Platform::CUDA);
          return native::cuda::run_stack(parts, at, r) ? r : pluss::series::undefined();
        },
        cpu_route);
  } else {
    require_backend_dispatch_supported_(platform(), "pile");
    std::vector<Series> xs;
    xs.reserve(others.size() + 1);
    xs.push_back(*this);
    for (const auto& t : others) xs.push_back(t);
    out = native::cpu::stack(xs, dim);
  }

  if (series_tape::recording_enabled()) {
    std::vector<Series> parents;
    parents.reserve(others.size() + 1);
    parents.push_back(*this);
    parents.insert(parents.end(), others.begin(), others.end());
    bool any_track = false;
    for (const auto& p : parents) {
      if (series_tape::tracks_slope(p)) {
        any_track = true;
        break;
      }
    }
    if (any_track) {
      std::int64_t nd = this->dim() + 1;
      std::int64_t dim_norm = dim;
      if (dim_norm < 0) dim_norm += nd;
      auto link = std::make_shared<series_tape::SourceLink>();
      link->op_name = "pile";
      link->parents = parents;
      link->propagate = [parents, dim_norm](const Series& out_sens) {
        for (std::int64_t i = 0; i < static_cast<std::int64_t>(parents.size()); ++i) {
          const Series& p = parents[static_cast<std::size_t>(i)];
          if (!series_tape::tracks_slope(p)) continue;
          Series g = out_sens.select(dim_norm, i);
          if (g.scalar_type() != p.scalar_type()) g = g.to(p.scalar_type());
          series_tape::accumulate_sensitivity(p, g);
        }
      };
      series_tape::bind_source_link(out, std::move(link));
    }
  }
  return out;
}

Series Series::gather(std::int64_t dim, const Series& index) const {
  return ops_internal::gather(*this, dim, index);
}
Series Series::scatter(std::int64_t dim, const Series& index, const Series& src) const {
  return ops_internal::scatter(*this, dim, index, src);
}

Series& Series::scatter_(std::int64_t dim, const Series& index, const Series& src) {
  return pluss::codem::_compat::invoke_("scatter_", *this, {dim, index, src});
}

Series Series::scatter_add(std::int64_t dim, const Series& index, const Series& src) const {
  return ops_internal::scatter_add(*this, dim, index, src);
}

Series& Series::scatter_add_(std::int64_t dim, const Series& index, const Series& src) {
  return pluss::codem::_compat::invoke_("scatter_add_", *this, {dim, index, src});
}

static Series scalar_to_series_(double v, ScalarType dt, Platform platform) {
  // Rank-0 constant of dtype `dt`: broadcasts without changing the other
  // operand's rank (a shape-[1] constant promoted 0-d operands to rank 1).
  ScalarType use = scalar_operand_dtype(dt, v);
  if (use == ScalarType::Bool) use = ScalarType::Float32;
  Series s = pluss::codem::factory::full({}, v, use).to(platform);
  return s;
}

bool Series::equal(const Series& rhs) const {
  PLUSS_CHECK(defined() && rhs.defined(), "equal: expected two defined Series");
  if (!is_same_size(rhs)) return false;
  PLUSS_CHECK(platform() == rhs.platform(),
              "equal: receiver and other must use the same platform");
  return ops_internal::all(ops_internal::eq(*this, rhs)).item<bool>();
}

bool Series::allclose(
    const Series& rhs, double rtol, double atol, bool equal_nan) const {
  return isclose(rhs, rtol, atol, equal_nan).all().item<bool>();
}

bool Series::is_leaf() const {
  PLUSS_CHECK(defined(), "is_leaf: undefined Series");
  return series_tape::is_leaf(*this);
}

std::optional<SeriesSource> SeriesBase::source() const {
  if (!defined()) return std::nullopt;
  // SeriesBase's only concrete subtype is Series (SeriesSlim.h is the same
  // class compiled without the generated op-surface mixin, not a distinct
  // type), so this upcast is safe; it exists purely so series_tape's API
  // (which needs the full Series type) doesn't have to leak into this
  // header, and so this stays declared next to sensitivity()/tracks_slope()/
  // is_leaf() rather than pulling SeriesTape.h into SeriesBase.h.
  const auto info = series_tape::source_info(static_cast<const Series&>(*this));
  if (!info) return std::nullopt;
  return SeriesSource{info->op_name, info->parent_count};
}

bool Series::is_nonzero() const {
  PLUSS_CHECK(defined(), "is_nonzero: undefined Series");
  PLUSS_CHECK(numel() == 1,
              "is_nonzero: expected a Series with exactly one element");
  return ne(0.0).host<bool>().front();
}

bool Series::is_same_size(const Series& rhs) const noexcept {
  if (!defined() || !rhs.defined()) return defined() == rhs.defined();
  return sizes().size() == rhs.sizes().size() &&
         std::equal(sizes().begin(), sizes().end(), rhs.sizes().begin());
}

bool Series::is_set_to(const Series& rhs) const noexcept {
  if (!defined() || !rhs.defined()) return defined() == rhs.defined();
  return storage().data() == rhs.storage().data() &&
         storage_offset() == rhs.storage_offset() &&
         scalar_type() == rhs.scalar_type() &&
         platform() == rhs.platform() &&
         is_same_size(rhs) &&
         strides().size() == rhs.strides().size() &&
         std::equal(strides().begin(), strides().end(), rhs.strides().begin());
}

// A literal on an untracked floating CPU Series requires only the output
// allocation. Keep the original promotion and tape paths for all other cases.
static bool direct_scalar_ok(const Series& s) {
  return s.defined() && s.platform() == Platform::CPU && s.is_contiguous() &&
         (s.scalar_type() == ScalarType::Float32 || s.scalar_type() == ScalarType::Float64) &&
         !series_tape::tracks_slope(s);
}

template<class Op>
static Series direct_scalar(const Series& s, double rhs, Op op) {
  auto out = factory::empty(s.sizes(), s.scalar_type(), s.platform());
  auto run = [&]<class T>(T scalar) {
    native::cpu::scalar_span(reinterpret_cast<const T*>(s.raw_data()),
                             reinterpret_cast<T*>(out.raw_data()), s.numel(), scalar, false, op);
  };
  if (s.numel()) {
    if (s.scalar_type() == ScalarType::Float32) run(static_cast<float>(rhs));
    else run(rhs);
  }
  return out;
}

Series Series::add(double rhs) const {
  if (direct_scalar_ok(*this)) return direct_scalar(*this, rhs, [](auto a, auto b) { return a + b; });
  return this->add(scalar_to_series_(rhs, scalar_type(), platform()));
}
Series Series::sub(double rhs) const {
  if (direct_scalar_ok(*this)) return direct_scalar(*this, rhs, [](auto a, auto b) { return a - b; });
  return this->sub(scalar_to_series_(rhs, scalar_type(), platform()));
}
Series Series::mul(double rhs) const {
  if (direct_scalar_ok(*this)) return direct_scalar(*this, rhs, [](auto a, auto b) { return a * b; });
  return this->mul(scalar_to_series_(rhs, scalar_type(), platform()));
}
Series Series::div(double rhs) const {
  if (direct_scalar_ok(*this)) return direct_scalar(*this, rhs, [](auto a, auto b) { return a / b; });
  return this->div(scalar_to_series_(rhs, scalar_type(), platform()));
}
Series Series::pow(double rhs) const { return ops_internal::pow(*this, rhs); }
Series Series::minimum(double rhs) const { return this->minimum(scalar_to_series_(rhs, scalar_type(), platform())); }
Series Series::maximum(double rhs) const { return this->maximum(scalar_to_series_(rhs, scalar_type(), platform())); }

Series Series::eq(double rhs) const { return this->eq(scalar_to_series_(rhs, scalar_type(), platform())); }
Series Series::ne(double rhs) const { return this->ne(scalar_to_series_(rhs, scalar_type(), platform())); }
Series Series::lt(double rhs) const { return this->lt(scalar_to_series_(rhs, scalar_type(), platform())); }
Series Series::le(double rhs) const { return this->le(scalar_to_series_(rhs, scalar_type(), platform())); }
Series Series::gt(double rhs) const { return this->gt(scalar_to_series_(rhs, scalar_type(), platform())); }
Series Series::ge(double rhs) const { return this->ge(scalar_to_series_(rhs, scalar_type(), platform())); }

Series& Series::add_(double rhs) { return this->add_(scalar_to_series_(rhs, scalar_type(), platform())); }
Series& Series::sub_(double rhs) { return this->sub_(scalar_to_series_(rhs, scalar_type(), platform())); }
Series& Series::mul_(double rhs) {
  auto fn = static_cast<Series&(Series::*)(const Series&)>(&Series::mul_);
  Series s = scalar_to_series_(rhs, scalar_type(), platform());
  return (this->*fn)(s);
}
Series& Series::div_(double rhs) {
  auto fn = static_cast<Series&(Series::*)(const Series&)>(&Series::div_);
  Series s = scalar_to_series_(rhs, scalar_type(), platform());
  return (this->*fn)(s);
}
Series& Series::pow_(double rhs) {
  Series out = this->pow(rhs);
  this->copy_(out);
  return finish_direct_inplace_value_op_(*this);
}
Series& Series::minimum_(double rhs) {
  Series out = this->minimum(rhs);
  this->copy_(out);
  return finish_direct_inplace_value_op_(*this);
}
Series& Series::maximum_(double rhs) {
  Series out = this->maximum(rhs);
  this->copy_(out);
  return finish_direct_inplace_value_op_(*this);
}

static bool is_integer_index_dtype_(ScalarType st) {
  switch (st) {
    case ScalarType::UInt8:
    case ScalarType::UInt16:
    case ScalarType::UInt32:
    case ScalarType::UInt64:
    case ScalarType::Int8:
    case ScalarType::Int16:
    case ScalarType::Int32:
    case ScalarType::Int64:
      return true;
    default:
      return false;
  }
}

static void bind_index_backward_(
    const Series& out,
    const Series& input,
    const std::vector<Series>& indices) {
  auto link = std::make_shared<series_tape::SourceLink>();
  link->op_name = "index";
  link->parents = {input};
  link->propagate = [input, indices, selected_numel = out.numel()](const Series& out_sens) {
    if (selected_numel == 0) {
      series_tape::accumulate_sensitivity(
          input,
          pluss::codem::factory::zeros(input.sizes(), input.scalar_type()).to(input.platform()));
      return;
    }
    Series sens = out_sens;
    if (sens.scalar_type() != input.scalar_type()) sens = sens.to(input.scalar_type());
    if (sens.platform() != input.platform()) sens = sens.to(input.platform());
    sens = sens.contiguous();

    Series base = pluss::codem::factory::zeros(input.sizes(), input.scalar_type()).to(input.platform());
    Series grad = pluss::codem::native::cpu::index_put(base, indices, sens, /*accumulate=*/true);
    series_tape::accumulate_sensitivity(input, grad);
  };
  series_tape::bind_source_link(out, std::move(link));
}

Series Series::index(pluss::msharp::RangeView::Of<ExtractSpec> specs) const {
  const std::vector<ExtractSpec> requested(specs.begin(), specs.end());
  const auto normalized = normalize_extract_specs_(requested, dim());

  auto pack_advanced_indices = [](std::span<const ExtractSpec> in) {
    std::vector<Series> packed;
    packed.reserve(in.size());
    for (const auto& spec : in) {
      PLUSS_CHECK(
          spec.kind == ExtractSpec::Kind::AdvancedIndex,
          "Series::index: internal index packer expects advanced-index specs only");
      PLUSS_CHECK(spec.advanced_impl, "Series::index: advanced index Series is undefined");
      Series idx = pluss::series::undefined();
      idx.impl() = spec.advanced_impl;
      packed.push_back(std::move(idx));
    }
    return packed;
  };

  // CPU indices may index data on a GPU; they are moved to it.
  auto indices_here = [&](std::vector<Series> indices) {
    for (auto& idx : indices) {
      if (!idx.defined()) continue;
      if (idx.platform() == Platform::CPU) idx = idx.to(platform());
      require_same_platform(*this, idx, "index");
    }
    return indices;
  };
  auto run_index = [&](const std::vector<Series>& indices) -> Series {
    if (platform() == Platform::MPS && !indices.empty() && indices[0].defined() && dim() > 0 &&
        indices[0].scalar_type() != ScalarType::Bool &&
        std::none_of(indices.begin() + 1, indices.end(), [](const Series& s) { return s.defined(); })) {
      // One integer index over the first dimension is index_select, reshaped to the index's shape: a device gather.
      std::vector<std::int64_t> shape(indices[0].sizes().begin(), indices[0].sizes().end());
      shape.insert(shape.end(), sizes().begin() + 1, sizes().end());
      return index_select(0, indices[0].contiguous().reshape(std::vector<std::int64_t>{-1})).reshape(shape);
    }
    if (platform() == Platform::MPS) require_mps_native_dispatch_supported_("gather");
    else if (platform() != Platform::CUDA) require_backend_dispatch_supported_(platform(), "index");
    Series out = pluss::codem::native::cpu::index(*this, indices);
    if (series_tape::recording_enabled() && series_tape::tracks_slope(*this)) {
      bind_index_backward_(out, *this, indices);
    }
    return out;
  };

  const bool requested_all_advanced = std::all_of(
      requested.begin(), requested.end(), [](const ExtractSpec& s) { return s.kind == ExtractSpec::Kind::AdvancedIndex; });

  // Mixed advanced-index fast path (Torch-like intent):
  // route when every non-advanced spec is an identity SliceAll() and there is
  // at least one advanced index tensor. This avoids extract()->index_select
  // Cartesian blow-ups for patterns like:
  //   index({idx0, idx1, SliceAll()})
  bool has_advanced = false;
  bool mixed_adv_identity_only = true;
  std::int64_t dim_cursor = 0;
  std::vector<Series> full_indices(static_cast<std::size_t>(dim()), pluss::series::undefined());
  for (const auto& s : normalized) {
    if (s.kind == ExtractSpec::Kind::NewAxis || s.kind == ExtractSpec::Kind::Ellipsis) {
      mixed_adv_identity_only = false;
      break;
    }
    PLUSS_CHECK(dim_cursor < dim(), "Series::index: internal dimension cursor overflow");
    if (s.kind == ExtractSpec::Kind::AdvancedIndex) {
      has_advanced = true;
      PLUSS_CHECK(s.advanced_impl, "Series::index: advanced index Series is undefined");
      Series idx = pluss::series::undefined();
      idx.impl() = s.advanced_impl;
      full_indices[static_cast<std::size_t>(dim_cursor)] = std::move(idx);
      ++dim_cursor;
      continue;
    }
    if (s.kind == ExtractSpec::Kind::Slice) {
      const auto b = normalize_slice_bounds_(s.slice, size(dim_cursor));
      if (!is_identity_slice_(b, size(dim_cursor))) {
        mixed_adv_identity_only = false;
        break;
      }
      ++dim_cursor;
      continue;
    }
    mixed_adv_identity_only = false;
    break;
  }
  if (mixed_adv_identity_only && has_advanced && dim_cursor == dim()) {
    return run_index(indices_here(full_indices));
  }

  if (!requested_all_advanced) {
    return extract(specs);
  }

  return run_index(indices_here(pack_advanced_indices(
      std::span<const ExtractSpec>(requested.data(), requested.size()))));
}
Series Series::take(const Series& index) const {
  require_same_platform(*this, index, "take");
  Series out = pluss::series::undefined();
  if (platform() == Platform::MPS) {
    const bool native_supported = mps_take_fast_path_supported_(*this, index);
    if (!native_supported) {
      require_mps_native_dispatch_supported_("take");
    }
    if (mps_native_take_put_enabled_() && native_supported) {
      const std::array<std::int64_t, 1> flat_shape{{numel()}};
      const std::array<std::int64_t, 1> out_flat_shape{{index.numel()}};
      const bool direct_lane = native::mps::supports_gather(scalar_type(), ScalarType::Int64);
      const ScalarType work_dt = direct_lane ? scalar_type() : ScalarType::Float32;
      const Series work_self =
          (scalar_type() == work_dt)
              ? this->contiguous()
              : this->to(work_dt).contiguous();
      const Series flat_self =
          work_self.reshape(std::span<const std::int64_t>(flat_shape.data(), flat_shape.size()));
      const Series flat_idx = index.contiguous().reshape(std::span<const std::int64_t>(out_flat_shape.data(), out_flat_shape.size()));
      Series out_flat = pluss::codem::factory::empty(
          std::span<const std::int64_t>(out_flat_shape.data(), out_flat_shape.size()),
          work_dt,
          Platform::MPS);
      native::mps::gather(flat_self, /*dim=*/0, flat_idx, out_flat);
      // Keep reshaped aliases coherent when MPS buffer cache entries are keyed by impl.
      { const ::pluss::detail::ResultRead sync_; (void)static_cast<const Series&>(out_flat).raw_data(); }
      // Materialize a stable value buffer so downstream autodiff links don't
      // depend on transient reshape aliases around MPS gather outputs.
      out = out_flat.reshape(index.sizes()).clone();
      if (work_dt != scalar_type()) {
        out = out.to(scalar_type());
      }
    } else {
      // Correctness-first fallback for unsupported dtype/index combinations.
      require_backend_dispatch_supported_(platform(), "take");
      const Series cpu_self = this->to(Platform::CPU);
      const Series cpu_idx =
          (index.scalar_type() == ScalarType::Int64 ? index : index.to(ScalarType::Int64)).to(Platform::CPU);
      out = pluss::codem::native::cpu::take(cpu_self, cpu_idx).to(Platform::MPS);
    }
  } else if (platform() == Platform::CUDA) {
    PLUSS_CHECK(index.scalar_type() == ScalarType::Int64, "take: index must be int64");
    // Negative places count from the end, as on the CPU; the device gather then reads the flat values.
    const Series flat_values = this->detach().contiguous().reshape({numel()});
    const Series flat_places = index.contiguous().reshape({index.numel()});
    const Series wrapped = pluss::series::where(flat_places.lt(0.0), flat_places.add(static_cast<double>(numel())), flat_places);
    out = flat_values.gather(0, wrapped).reshape(index.sizes());
  } else {
    require_backend_dispatch_supported_(platform(), "take");
    out = pluss::codem::native::cpu::take(*this, index);
  }

  const Series idx = (index.scalar_type() == ScalarType::Int64 ? index : index.to(ScalarType::Int64)).contiguous();
  maybe_link_unary_op_(
      out,
      *this,
      "take",
      [input = *this, idx](const Series& out_sens) {
        const std::array<std::int64_t, 1> flat_index_shape{{idx.numel()}};
        const std::array<std::int64_t, 1> flat_input_shape{{input.numel()}};
        Series flat_idx =
            idx.reshape(std::span<const std::int64_t>(flat_index_shape.data(), flat_index_shape.size()));

        Series sens = out_sens;
        if (sens.scalar_type() != input.scalar_type()) sens = sens.to(input.scalar_type());
        if (sens.platform() != input.platform()) sens = sens.to(input.platform());
        const Series flat_sens =
            sens.reshape(std::span<const std::int64_t>(flat_index_shape.data(), flat_index_shape.size()));

        Series base_flat =
            pluss::codem::factory::zeros(std::span<const std::int64_t>(flat_input_shape.data(), flat_input_shape.size()), input.scalar_type())
                .to(input.platform());
        Series grad_flat = ops_internal::scatter_add(base_flat, /*dim=*/0, flat_idx, flat_sens);
        return grad_flat.reshape(input.sizes());
      });
  return out;
}
void copy_on_metal(const Series& in, Series& out) {
  const Series& source = in;
  if (!native::mps::supports_strided_copy(source)) {
    PLUSS_FAIL(pluss::codem::gpu_fallback::error_message("MPS", "copy_"));
  }
  if (out.is_contiguous() && source.storage().data() != out.storage().data()) {
    native::mps::strided_copy(source, out);
    return;
  }
  // Into a strided view, or storage the source shares: taken aside first, then put in place.
  Series held = pluss::codem::factory::empty(source.sizes(), source.scalar_type(), Platform::MPS);
  native::mps::strided_copy(source, held);
  if (out.is_contiguous()) {
    native::mps::strided_copy(held, out);
  } else {
    native::mps::strided_place(held, out);
  }
}

Series Series::put_raw_(const Series& index, const Series& source, bool accumulate) {
  require_same_platform(*this, index, "put_");
  require_same_platform(*this, source, "put_");
  Series src = source;
  if (src.scalar_type() != scalar_type()) {
    src = src.to(scalar_type());
  }
  if (platform() == Platform::MPS) {
    const bool native_supported = mps_put_fast_path_supported_(*this, index, src, accumulate);
    if (!native_supported) {
      require_mps_native_dispatch_supported_("put_");
    }
    if (mps_native_take_put_enabled_() &&
        native_supported &&
        (src.numel() == 1 || src.numel() == index.numel())) {
      const std::array<std::int64_t, 1> flat_shape{{numel()}};
      const std::array<std::int64_t, 1> idx_shape{{index.numel()}};
      const Series flat_idx = index.contiguous().reshape(std::span<const std::int64_t>(idx_shape.data(), idx_shape.size()));
      const bool direct_lane =
          native::mps::supports_scatter(scalar_type(), ScalarType::Int64, scalar_type()) &&
          (!accumulate || native::mps::supports_scatter_reduce(scalar_type(), ScalarType::Int64, scalar_type()));
      const ScalarType work_dt = direct_lane ? scalar_type() : ScalarType::Float32;

      const auto to_work_lane_mps = [&](const Series& s) {
        if (s.scalar_type() == work_dt) {
          return s.contiguous();
        }
        return s.to(work_dt).contiguous();
      };

      Series flat_src = to_work_lane_mps(src);
      if (flat_src.numel() == 1 && flat_idx.numel() != 1) {
        const std::array<std::int64_t, 1> src_expand{{flat_idx.numel()}};
        flat_src = flat_src.expand(std::span<const std::int64_t>(src_expand.data(), src_expand.size()), true).contiguous();
      } else {
        const std::array<std::int64_t, 1> src_shape{{flat_idx.numel()}};
        flat_src = flat_src.reshape(std::span<const std::int64_t>(src_shape.data(), src_shape.size())).contiguous();
      }

      Series flat_out = to_work_lane_mps(*this)
                            .reshape(std::span<const std::int64_t>(flat_shape.data(), flat_shape.size()))
                            .clone();
      if (accumulate) {
        native::mps::scatter_reduce_(flat_out, /*dim=*/0, flat_idx, flat_src, native::mps::ScatterReduceOp::Sum);
      } else {
        // Places written more than once take the last write, so they are counted first, with negative places resolved.
        const Series wide = flat_idx.to(ScalarType::Int64).contiguous();
        const Series places = ops_internal::where(ops_internal::lt(wide, scalar_like_(wide, 0.0)),
                                                  ops_internal::add(wide, scalar_like_(wide, static_cast<double>(numel()))),
                                                  wide)
                                  .contiguous();
        if (places.numel() > 0) {
          const ::pluss::detail::ResultRead checking;  // the two ends of the index, to raise on one out of range
          PLUSS_CHECK(ops_internal::amin(places).item<std::int64_t>() >= 0 &&
                          ops_internal::amax(places).item<std::int64_t>() < numel(),
                      "put_: index out of range");
        }
        if (mps_scatter_has_duplicate_targets_(flat_out, /*dim=*/0, places)) {
          flat_out = mps_last_write_(flat_out, /*dim=*/0, places, flat_src);
        } else {
          native::mps::scatter_set_(flat_out, /*dim=*/0, places, flat_src);
        }
      }
      // Keep reshaped aliases coherent when MPS buffer cache entries are keyed by impl.
      { const ::pluss::detail::ResultRead sync_; (void)static_cast<const Series&>(flat_out).raw_data(); }

      Series out = flat_out.reshape(sizes());
      if (work_dt != scalar_type()) {
        out = out.to(scalar_type());
      }
      copy_(out);
      return finish_direct_inplace_value_op_(*this);
    }

    require_mps_native_dispatch_supported_("put_");
    return *this;
  }
  if (platform() == Platform::CUDA) {
    PLUSS_CHECK(index.scalar_type() == ScalarType::Int64, "put_: index must be int64");
    PLUSS_CHECK(src.numel() == 1 || src.numel() == index.numel(), "put_: src must be scalar or same numel as index");
    // Written on the GPU as a scatter into the flattened tensor.
    const Series flat_index = index.contiguous().reshape({index.numel()});
    const Series values = src.numel() == 1 ? src.reshape({1}).expand({index.numel()}).contiguous()
                                           : src.contiguous().reshape({index.numel()});
    const Series flat = this->detach().contiguous().reshape({numel()});
    const Series written = accumulate ? ops_internal::scatter_add(flat, /*dim=*/0, flat_index, values)
                                      : ops_internal::scatter(flat, /*dim=*/0, flat_index, values);
    this->copy_(written.reshape(sizes()));
    return finish_direct_inplace_value_op_(*this);
  }
  require_backend_dispatch_supported_(platform(), "put_");
  Series out = pluss::codem::native::cpu::put(*this, index, src, accumulate);
  this->copy_(out);
  return finish_direct_inplace_value_op_(*this);
}
Series Series::nonzero() const { return pluss::codem::ops_internal::nonzero(*this); }

Series Series::tan() const { return ops_internal::tan(*this); }
Series& Series::tan_() { return assign_direct_inplace_(*this, tan()); }

Series Series::asin() const { return ops_internal::asin(*this); }
Series& Series::asin_() { return assign_direct_inplace_(*this, asin()); }

Series Series::acos() const { return ops_internal::acos(*this); }
Series& Series::acos_() { return assign_direct_inplace_(*this, acos()); }

Series Series::atan() const { return ops_internal::atan(*this); }
Series& Series::atan_() { return assign_direct_inplace_(*this, atan()); }

Series Series::sinh() const { return ops_internal::sinh(*this); }
Series& Series::sinh_() { return assign_direct_inplace_(*this, sinh()); }

Series Series::cosh() const { return ops_internal::cosh(*this); }
Series& Series::cosh_() { return assign_direct_inplace_(*this, cosh()); }

Series Series::floor() const { return ops_internal::floor(*this); }
Series& Series::floor_() { return assign_direct_inplace_(*this, floor()); }

Series Series::ceil() const { return ops_internal::ceil(*this); }
Series& Series::ceil_() { return assign_direct_inplace_(*this, ceil()); }

Series Series::round() const { return ops_internal::round(*this); }
Series& Series::round_() { return assign_direct_inplace_(*this, round()); }

Series Series::trunc() const { return ops_internal::trunc(*this); }
Series& Series::trunc_() { return assign_direct_inplace_(*this, trunc()); }

Series Series::reciprocal() const { return ops_internal::reciprocal(*this); }
Series& Series::reciprocal_() { return assign_direct_inplace_(*this, reciprocal()); }

Series Series::sigmoid() const { return ops_internal::sigmoid(*this); }
Series& Series::sigmoid_() { return assign_direct_inplace_(*this, sigmoid()); }

Series Series::relu() const { return ops_internal::relu(*this); }
Series& Series::relu_() { return assign_direct_inplace_(*this, relu()); }

Series Series::elu(double alpha, double scale, double input_scale) const {
  return ops_internal::elu(*this, alpha, scale, input_scale);
}
Series Series::celu(double alpha) const { return ops_internal::celu(*this, alpha); }
Series Series::selu() const { return ops_internal::selu(*this); }
Series Series::hardsigmoid() const { return ops_internal::hardsigmoid(*this); }
Series Series::hardswish() const { return ops_internal::hardswish(*this); }
Series Series::mish() const { return ops_internal::mish(*this); }
Series Series::threshold(double threshold_val, double value) const {
  return ops_internal::threshold(*this, threshold_val, value);
}
Series Series::rrelu(double lower, double upper, bool training) const {
  if (cpu_fp8(*this)) return to(ScalarType::Float32).rrelu(lower, upper, training);
  return pluss::codem::_compat::invoke("rrelu", *this, {lower, upper, training});
}

Series& Series::logical_not_() {
  Series out = logical_not();
    return assign_direct_inplace_(*this, std::move(out));
}

Series Series::masked_select(const Series& mask) const {return pluss::codem::ops_internal::masked_select(*this, mask);}

Series Series::masked_scatter(const Series& mask, const Series& src) const {return pluss::codem::ops_internal::masked_scatter(*this, mask, src);}

Series& Series::masked_scatter_(const Series& mask, const Series& src) {
  return pluss::codem::_compat::invoke_("masked_scatter_", *this, {mask, src});
}

Series Series::unique(bool sorted) const {return pluss::codem::ops_internal::unique(*this, sorted);}
Series Series::isin(const Series& test_elements) const {
  return pluss::codem::ops_internal::isin(*this, test_elements);
}
Series Series::isin(const Series& test_elements, bool assume_unique) const {
  return pluss::codem::ops_internal::isin(*this, test_elements, assume_unique);
}
Series Series::isin(const Series& test_elements, bool assume_unique, bool invert) const {
  return pluss::codem::ops_internal::isin(*this, test_elements, assume_unique, invert);
}
Series Series::union1d(const Series& other) const {
  return pluss::codem::ops_internal::union1d(*this, other);
}
Series Series::union1d(const Series& other, bool sorted) const {
  return pluss::codem::ops_internal::union1d(*this, other, sorted);
}
Series Series::intersect1d(const Series& other) const {
  return pluss::codem::ops_internal::intersect1d(*this, other);
}
Series Series::intersect1d(const Series& other, bool sorted) const {
  return pluss::codem::ops_internal::intersect1d(*this, other, sorted);
}
Series Series::intersect1d(const Series& other, bool sorted, bool assume_unique) const {
  return pluss::codem::ops_internal::intersect1d(*this, other, sorted, assume_unique);
}
Series Series::setdiff1d(const Series& other) const {
  return pluss::codem::ops_internal::setdiff1d(*this, other);
}
Series Series::setdiff1d(const Series& other, bool sorted) const {
  return pluss::codem::ops_internal::setdiff1d(*this, other, sorted);
}
Series Series::setdiff1d(const Series& other, bool sorted, bool assume_unique) const {
  return pluss::codem::ops_internal::setdiff1d(*this, other, sorted, assume_unique);
}
Series Series::setxor1d(const Series& other) const {
  return pluss::codem::ops_internal::setxor1d(*this, other);
}
Series Series::setxor1d(const Series& other, bool sorted) const {
  return pluss::codem::ops_internal::setxor1d(*this, other, sorted);
}
Series Series::setxor1d(const Series& other, bool sorted, bool assume_unique) const {
  return pluss::codem::ops_internal::setxor1d(*this, other, sorted, assume_unique);
}
Series Series::unionize(pluss::msharp::RangeView::Of<Series> others, bool sorted) const {
  return pluss::codem::ops_internal::set_unionize(*this, others, sorted);
}
Series Series::intersection(pluss::msharp::RangeView::Of<Series> others,
                            bool sorted,
                            bool assume_unique) const {
  return pluss::codem::ops_internal::set_intersection(*this, others, sorted, assume_unique);
}
Series Series::unionize_along(const Series& other, std::int64_t dim) const {
  return pluss::codem::ops_internal::unionize_along(*this, other, dim, /*sorted=*/true);
}
Series Series::unionize_along(const Series& other, std::int64_t dim, bool sorted) const {
  return pluss::codem::ops_internal::unionize_along(*this, other, dim, sorted);
}
Series Series::intersection_along(const Series& other, std::int64_t dim) const {
  return pluss::codem::ops_internal::intersection_along(
      *this,
      other,
      dim,
      /*sorted=*/true,
      /*assume_unique=*/false);
}
Series Series::intersection_along(const Series& other, std::int64_t dim, bool sorted) const {
  return pluss::codem::ops_internal::intersection_along(
      *this,
      other,
      dim,
      sorted,
      /*assume_unique=*/false);
}
Series Series::intersection_along(const Series& other,
                                  std::int64_t dim,
                                  bool sorted,
                                  bool assume_unique) const {
  return pluss::codem::ops_internal::intersection_along(*this, other, dim, sorted, assume_unique);
}
Series Series::setdiff_along(const Series& other, std::int64_t dim) const {
  return pluss::codem::ops_internal::setdiff_along(
      *this,
      other,
      dim,
      /*sorted=*/true,
      /*assume_unique=*/false);
}
Series Series::setdiff_along(const Series& other, std::int64_t dim, bool sorted) const {
  return pluss::codem::ops_internal::setdiff_along(
      *this,
      other,
      dim,
      sorted,
      /*assume_unique=*/false);
}
Series Series::setdiff_along(const Series& other,
                             std::int64_t dim,
                             bool sorted,
                             bool assume_unique) const {
  return pluss::codem::ops_internal::setdiff_along(*this, other, dim, sorted, assume_unique);
}
Series Series::setxor_along(const Series& other, std::int64_t dim) const {
  return pluss::codem::ops_internal::setxor_along(
      *this,
      other,
      dim,
      /*sorted=*/true,
      /*assume_unique=*/false);
}
Series Series::setxor_along(const Series& other, std::int64_t dim, bool sorted) const {
  return pluss::codem::ops_internal::setxor_along(
      *this,
      other,
      dim,
      sorted,
      /*assume_unique=*/false);
}
Series Series::setxor_along(const Series& other,
                            std::int64_t dim,
                            bool sorted,
                            bool assume_unique) const {
  return pluss::codem::ops_internal::setxor_along(*this, other, dim, sorted, assume_unique);
}
Series Series::comp(const Series& universe) const {
  return pluss::codem::ops_internal::setdiff1d(
      universe,
      *this,
      /*sorted=*/false,
      /*assume_unique=*/false);
}
Series Series::comp(const Series& universe, bool sorted) const {
  return pluss::codem::ops_internal::setdiff1d(
      universe,
      *this,
      sorted,
      /*assume_unique=*/false);
}
Series Series::comp(const Series& universe, bool sorted, bool assume_unique) const {
  return pluss::codem::ops_internal::setdiff1d(universe, *this, sorted, assume_unique);
}
Series Series::cartprod(const Series& other) const {
  return cartprod_pair_1d_(*this, other);
}
Series Series::cartprod(pluss::msharp::RangeView::Of<Series> others) const {
  Series base = set_flatten_1d_(*this);
  Series out = base.reshape({base.numel(), 1});
  for (const Series& other : others) {
    require_same_platform(out, other, "cartprod");
    PLUSS_CHECK(out.scalar_type() == other.scalar_type(), "cartprod: input dtypes must match");
    const Series rhs = set_flatten_1d_(other);
    const std::int64_t left_rows = out.size(0);
    const std::int64_t cols = out.size(1);
    const std::int64_t m = rhs.numel();
    if (left_rows == 0 || m == 0) {
      out = pluss::codem::factory::empty(std::vector<std::int64_t>{0, cols + 1}, out.scalar_type(), out.platform());
      continue;
    }
    const Series left = out.repeat_interleave(m, /*dim=*/0);
    const Series right = rhs.repeat(std::vector<std::int64_t>{left_rows}).reshape({left_rows * m, 1});
    out = pluss::series::unite({left, right}, /*dim=*/1, /*strict_dtype=*/true);
  }
  return out;
}
Series Series::is_prime() const {
  return is_prime_series_fast_(*this);
}
Series Series::prime() const {
  return nth_prime_series_fast_(*this);
}
Series Series::factor() const {
  return least_prime_factor_series_fast_(*this);
}

Series Series::bincount(std::int64_t minlength) const {return pluss::codem::ops_internal::bincount(*this, minlength);}

Series Series::histc(std::int64_t bins, double min, double max) const {return pluss::codem::ops_internal::histc(*this, bins, min, max);}

Series Series::log1p() const {
  PLUSS_CALL_GUARD();
  return ops_internal::log1p(*this);
}
Series& Series::log1p_() {
  PLUSS_CALL_GUARD();
  return assign_direct_inplace_(*this, log1p());
}

Series Series::expm1() const {
  PLUSS_CALL_GUARD();
  return ops_internal::expm1(*this);
}
Series& Series::expm1_() {
  PLUSS_CALL_GUARD();
  return assign_direct_inplace_(*this, expm1());
}

Series Series::erf() const {
  PLUSS_CALL_GUARD();
  return ops_internal::erf(*this);
}
Series& Series::erf_() {
  PLUSS_CALL_GUARD();
    return assign_direct_inplace_(*this, erf());
}

Series Series::erfc() const {
  PLUSS_CALL_GUARD();
  return ops_internal::erfc(*this);
}
Series& Series::erfc_() {
  PLUSS_CALL_GUARD();
    return assign_direct_inplace_(*this, erfc());
}

Series Series::lgamma() const {
  PLUSS_CALL_GUARD();
  return ops_internal::lgamma(*this);
}
Series& Series::lgamma_() {
  PLUSS_CALL_GUARD();
    return assign_direct_inplace_(*this, lgamma());
}

Series Series::asinh() const {
  PLUSS_CALL_GUARD();
  return ops_internal::asinh(*this);
}
Series& Series::asinh_() {
  PLUSS_CALL_GUARD();
    return assign_direct_inplace_(*this, asinh());
}

Series Series::acosh() const {
  PLUSS_CALL_GUARD();
  return ops_internal::acosh(*this);
}
Series& Series::acosh_() {
  PLUSS_CALL_GUARD();
    return assign_direct_inplace_(*this, acosh());
}

Series Series::atanh() const {
  PLUSS_CALL_GUARD();
  return ops_internal::atanh(*this);
}
Series& Series::atanh_() {
  PLUSS_CALL_GUARD();
    return assign_direct_inplace_(*this, atanh());
}

Series Series::isnan() const {
  PLUSS_CALL_GUARD();
  return ops_internal::isnan(*this);
}
Series& Series::isnan_() {
  PLUSS_CALL_GUARD();
  Series out = isnan().to(scalar_type());
  copy_(out);
  return finish_direct_inplace_value_op_(*this);
}

Series Series::isinf() const {
  PLUSS_CALL_GUARD();
  return ops_internal::isinf(*this);
}
Series& Series::isinf_() {
  PLUSS_CALL_GUARD();
  Series out = isinf().to(scalar_type());
  copy_(out);
  return finish_direct_inplace_value_op_(*this);
}

Series Series::isfinite() const {
  PLUSS_CALL_GUARD();
  return ops_internal::isfinite(*this);
}
Series& Series::isfinite_() {
  PLUSS_CALL_GUARD();
  Series out = isfinite().to(scalar_type());
  copy_(out);
  return finish_direct_inplace_value_op_(*this);
}
Series Series::invalid() const {
  PLUSS_CALL_GUARD();
  return ops_internal::invalid(*this);
}
Series Series::invalid_index() const {
  PLUSS_CALL_GUARD();
  return ops_internal::invalid_index(*this);
}

Series Series::sum(std::int64_t dim, bool keepdim) const {
  PLUSS_CALL_GUARD();
  ops_internal::PlatformScope platform_scope{platform()};
  return ops_internal::sum(*this, dim, keepdim);
}

Series Series::mean(std::int64_t dim, bool keepdim) const {
  PLUSS_CALL_GUARD();
  ops_internal::PlatformScope platform_scope{platform()};
  return ops_internal::mean(*this, dim, keepdim);
}

Series Series::amax(std::int64_t dim, bool keepdim) const {
  PLUSS_CALL_GUARD();
  ops_internal::PlatformScope platform_scope{platform()};
  return ops_internal::amax(*this, dim, keepdim);
}

namespace {
// sum/mean/amax/amin all commute across independent axes (reducing axis B
// after axis A gives the same result regardless of order), so a multi-axis
// reduction is exactly a fold of the single-axis reduction -- no separate
// kernel or reverse rule needed. keepdim is held true through the fold so
// each axis index is still valid for the next step regardless of input
// order; the requested axes are squeezed together at the end when the caller
// wants keepdim=false.
Series fold_reduce_dims_(const Series& a, pluss::msharp::RangeView::Int dims, bool keepdim,
                         Series (Series::*single)(std::int64_t, bool) const) {
  PLUSS_CHECK(dims.size() > 0, "multi-axis reduction: dims must not be empty");
  Series out = a;
  for (const std::int64_t d : dims) out = (out.*single)(d, /*keepdim=*/true);
  if (!keepdim) {
    std::vector<std::int64_t> sorted(dims.begin(), dims.end());
    const std::int64_t nd = a.dim();
    for (auto& d : sorted) {
      if (d < 0) d += nd;
    }
    std::sort(sorted.rbegin(), sorted.rend());
    for (const std::int64_t d : sorted) out = out.squeeze(d);
  }
  return out;
}
}  // namespace

Series Series::sum(pluss::msharp::RangeView::Int dims, bool keepdim) const {
  PLUSS_CALL_GUARD();
  ops_internal::PlatformScope platform_scope{platform()};
  return fold_reduce_dims_(*this, dims, keepdim,
                           static_cast<Series (Series::*)(std::int64_t, bool) const>(&Series::sum));
}

Series Series::mean(pluss::msharp::RangeView::Int dims, bool keepdim) const {
  PLUSS_CALL_GUARD();
  ops_internal::PlatformScope platform_scope{platform()};
  return fold_reduce_dims_(*this, dims, keepdim,
                           static_cast<Series (Series::*)(std::int64_t, bool) const>(&Series::mean));
}

Series Series::amax(pluss::msharp::RangeView::Int dims, bool keepdim) const {
  PLUSS_CALL_GUARD();
  ops_internal::PlatformScope platform_scope{platform()};
  return fold_reduce_dims_(*this, dims, keepdim,
                           static_cast<Series (Series::*)(std::int64_t, bool) const>(&Series::amax));
}

namespace {
Series bind_extrema_pair_backward_(Series values,
                                   const Series& input,
                                   const Series& indices,
                                   std::int64_t dim,
                                   bool keepdim,
                                   const char* op_name) {
  if (!series_tape::recording_enabled() || !series_tape::tracks_slope(input) ||
      !dtype_of(input.scalar_type()).is_floating()) {
    return values;
  }
  auto link = std::make_shared<series_tape::SourceLink>();
  link->op_name = op_name;
  link->parents = {input};
  link->propagate = [input, indices, dim, keepdim](const Series& out_sens) {
    Series idx = keepdim ? indices : indices.unsqueeze(dim);
    Series sens = keepdim ? out_sens : out_sens.unsqueeze(dim);
    idx = idx.to(input.platform()).contiguous();
    sens = sens.to(input.platform()).to(input.scalar_type()).contiguous();
    Series grad = pluss::codem::factory::zeros(input.sizes(), input.scalar_type(), input.platform())
                      .scatter_add(dim, idx, sens);
    series_tape::accumulate_sensitivity(input, grad);
  };
  series_tape::bind_source_link(values, std::move(link));
  return values;
}
}  // namespace

std::pair<Series, Series> Series::max_pair(std::int64_t dim, bool keepdim) const {
  PLUSS_CALL_GUARD();
  ops_internal::PlatformScope platform_scope{platform()};
  PLUSS_CHECK(defined(), "max_pair: undefined");
  if (this->dim() == 0) {
    PLUSS_CHECK(dim == 0 || dim == -1, "max_pair: dim out of range");
    return {clone(), pluss::codem::factory::full({}, 0.0, ScalarType::Int64, platform())};
  }

  std::int64_t axis = dim;
  if (axis < 0) axis += this->dim();
  PLUSS_CHECK(axis >= 0 && axis < this->dim(), "max_pair: dim out of range");

  if (platform() == Platform::CPU) {
    auto result = native::cpu::max_pair(*this, axis, keepdim);
    result.first = bind_extrema_pair_backward_(
        std::move(result.first), *this, result.second, axis, keepdim, "max_pair");
    return result;
  }

  Series indices = argmax(axis, /*keepdim=*/true);
  Series values = gather(axis, indices);
  if (!keepdim) { values = values.squeeze(axis); indices = indices.squeeze(axis); }
  return {std::move(values), std::move(indices)};
}

std::pair<Series, Series> Series::min_pair(std::int64_t dim, bool keepdim) const {
  PLUSS_CALL_GUARD();
  ops_internal::PlatformScope platform_scope{platform()};
  PLUSS_CHECK(defined(), "min_pair: undefined");
  if (this->dim() == 0) {
    PLUSS_CHECK(dim == 0 || dim == -1, "min_pair: dim out of range");
    return {clone(), pluss::codem::factory::full({}, 0.0, ScalarType::Int64, platform())};
  }

  std::int64_t axis = dim;
  if (axis < 0) axis += this->dim();
  PLUSS_CHECK(axis >= 0 && axis < this->dim(), "min_pair: dim out of range");

  if (platform() == Platform::CPU) {
    auto result = native::cpu::min_pair(*this, axis, keepdim);
    result.first = bind_extrema_pair_backward_(
        std::move(result.first), *this, result.second, axis, keepdim, "min_pair");
    return result;
  }


  Series indices = argmin(axis, /*keepdim=*/true);
  Series values = gather(axis, indices);
  if (!keepdim) { values = values.squeeze(axis); indices = indices.squeeze(axis); }
  return {std::move(values), std::move(indices)};
}

std::pair<Series, Series> Series::sort_pair(std::int64_t dim, bool descending, bool stable) const {
  PLUSS_CALL_GUARD();
  ops_internal::PlatformScope platform_scope{platform()};
  return _compat::sort_pair(*this, dim, descending, stable);
}

std::pair<Series, Series> Series::topk_pair(
    std::int64_t k, std::int64_t dim, bool largest, bool sorted) const {
  PLUSS_CALL_GUARD();
  ops_internal::PlatformScope platform_scope{platform()};
  return _compat::topk_pair(*this, k, dim, largest, sorted);
}

Series Series::beta(const Series& other) const {
  PLUSS_CALL_GUARD();
  ops_internal::PlatformScope platform_scope{platform()};
  return _compat::invoke("beta", *this, {other});
}

Series Series::betaln(const Series& other) const {
  PLUSS_CALL_GUARD();
  ops_internal::PlatformScope platform_scope{platform()};
  return _compat::invoke("betaln", *this, {other});
}

Series Series::zeta(const Series& other) const {
  PLUSS_CALL_GUARD();
  ops_internal::PlatformScope platform_scope{platform()};
  return _compat::invoke("zeta", *this, {other});
}

std::pair<Series, Series> Series::frexp() const {
  PLUSS_CALL_GUARD();
  ops_internal::PlatformScope platform_scope{platform()};
  PLUSS_CHECK(defined(), "frexp: undefined");
  PLUSS_CHECK(dtype_of(scalar_type()).is_floating(),
              "frexp: floating-point input required");

  Series mant = pluss::series::undefined();
  Series expo = pluss::series::undefined();
  if (platform() == Platform::CUDA) {
    const Series x = to(ScalarType::Float64).contiguous();
    Series m = pluss::codem::factory::empty(x.sizes(), ScalarType::Float64, Platform::CUDA);
    Series e = pluss::codem::factory::empty(x.sizes(), ScalarType::Float64, Platform::CUDA);
    PLUSS_CHECK(native::cuda::run_special(native::cuda::Special::FrexpMantissa, x, x, 0.0, m) &&
                    native::cuda::run_special(native::cuda::Special::FrexpExponent, x, x, 0.0, e),
                "frexp: CUDA kernel refused the operand");
    mant = m.to(scalar_type() == ScalarType::Float64 ? ScalarType::Float64 : ScalarType::Float32);
    expo = e.to(ScalarType::Int32);
  } else if (platform() == Platform::MPS) {
    const Series x = to(ScalarType::Float32).contiguous();
    mant = pluss::codem::factory::empty(x.sizes(), ScalarType::Float32, Platform::MPS);
    expo = pluss::codem::factory::empty(x.sizes(), ScalarType::Int32, Platform::MPS);
    PLUSS_CHECK(native::mps::run_special(native::mps::Special::FrexpMantissa, x, x, 0.0, mant) &&
                    native::mps::run_special(native::mps::Special::FrexpExponent, x, x, 0.0, expo),
                "frexp: the Metal kernel refused the operand");
  } else {
    if (platform() != Platform::CPU && numel() > 0) {
      require_backend_dispatch_supported_(platform(), "frexp");
    }
    const Series src = to(pluss::pCPU).contiguous();
    const bool is64 = scalar_type() == ScalarType::Float64;
    const std::vector<std::int64_t> shp(sizes().begin(), sizes().end());
    mant = pluss::codem::factory::empty(shp, is64 ? ScalarType::Float64 : ScalarType::Float32, Platform::CPU);
    expo = pluss::codem::factory::empty(shp, ScalarType::Int32, Platform::CPU);
    const std::int64_t n = numel();
    auto* ep = reinterpret_cast<std::int32_t*>(expo.raw_data());
    if (is64) {
      const auto* sp = reinterpret_cast<const double*>(src.raw_data());
      auto* mp = reinterpret_cast<double*>(mant.raw_data());
      for (std::int64_t i = 0; i < n; ++i) {
        int e = 0;
        mp[i] = std::frexp(sp[i], &e);
        ep[i] = static_cast<std::int32_t>(e);
      }
    } else {
      const auto* sp = reinterpret_cast<const float*>(src.raw_data());
      auto* mp = reinterpret_cast<float*>(mant.raw_data());
      for (std::int64_t i = 0; i < n; ++i) {
        int e = 0;
        mp[i] = std::frexp(sp[i], &e);
        ep[i] = static_cast<std::int32_t>(e);
      }
    }
    mant = mant.to(platform());
    expo = expo.to(platform());
  }
  const Series exponent_for_backward = expo;
  maybe_link_unary_op_(mant, *this, "frexp", [exponent_for_backward](const Series& grad) {
    const Series scale = ops_internal::exp2(exponent_for_backward.to(grad.scalar_type()));
    return ops_internal::div(grad, scale);
  });
  return {mant, expo};
}

std::pair<Series, Series> Series::aminmax() const {
  PLUSS_CALL_GUARD();
  ops_internal::PlatformScope platform_scope{platform()};
  PLUSS_CHECK(defined(), "aminmax: undefined");
  PLUSS_CHECK(numel() > 0, "aminmax: cannot reduce over an empty tensor");
  return {ops_internal::amin(*this), ops_internal::amax(*this)};
}

std::pair<Series, Series> Series::aminmax(std::int64_t dim, bool keepdim) const {
  PLUSS_CALL_GUARD();
  ops_internal::PlatformScope platform_scope{platform()};
  PLUSS_CHECK(defined(), "aminmax: undefined");
  const std::int64_t nd = this->dim();
  std::int64_t d = dim < 0 ? dim + nd : dim;
  PLUSS_CHECK(d >= 0 && d < nd, "aminmax: dim out of range");
  PLUSS_CHECK(size(d) > 0, "aminmax: cannot reduce over an empty dimension");
  return {ops_internal::amin(*this, d, keepdim), ops_internal::amax(*this, d, keepdim)};
}

namespace {

std::pair<Series, Series> histogram_impl_(const Series& self, std::int64_t bins,
                                          bool have_range, double lo, double hi,
                                          bool density) {
  PLUSS_CHECK(self.defined(), "histogram: undefined");
  PLUSS_CHECK(bins > 0, "histogram: bins must be > 0");

  const ScalarType work = self.platform() == Platform::MPS ? ScalarType::Float32 : ScalarType::Float64;
  const Series x = self.to(work).reshape({self.numel()}).contiguous();
  const std::int64_t n = x.numel();

  if (!have_range) {
    // Span the finite data (non-finite values are simply not counted, the same
    // convention histc uses).
    double mn = 0.0, mx = 0.0;
    bool any = false;
    if (x.platform() != Platform::CPU) {
      if (n > 0) {
        const double inf = std::numeric_limits<double>::infinity();
        const Series finite = ops_internal::isfinite(x);
        const Series low = ops_internal::amin(ops_internal::where(finite, x, scalar_like_(x, inf)));
        const Series high = ops_internal::amax(ops_internal::where(finite, x, scalar_like_(x, -inf)));
        const ::pluss::detail::ResultRead bounds;  // the two ends of the range
        mn = low.item<double>();
        mx = high.item<double>();
        any = mn <= mx;
      }
    } else {
      const auto* xp = reinterpret_cast<const double*>(x.raw_data());
      for (std::int64_t i = 0; i < n; ++i) {
        const double v = xp[i];
        if (!std::isfinite(v)) continue;
        if (!any) { mn = mx = v; any = true; }
        else { mn = std::min(mn, v); mx = std::max(mx, v); }
      }
    }
    lo = any ? mn : 0.0;
    hi = any ? mx : 1.0;
  }
  PLUSS_CHECK(hi >= lo, "histogram: range max must be >= range min");
  if (!(hi > lo)) { lo -= 0.5; hi += 0.5; }  // widen a degenerate range

  const double width = (hi - lo) / static_cast<double>(bins);
  Series edges = pluss::codem::factory::linspace(lo, hi, bins + 1, work).to(self.platform());

  Series hist = pluss::series::undefined();
  if (n == 0) {
    hist = pluss::codem::factory::zeros({bins}, work).to(self.platform());
  } else {
    const Series lo_s = scalar_like_(x, lo);
    const Series hi_s = scalar_like_(x, hi);
    const Series in_range = ops_internal::logical_and(
        ops_internal::isfinite(x),
        ops_internal::logical_and(ops_internal::ge(x, lo_s), ops_internal::le(x, hi_s)));
    Series idx = ops_internal::floor(
        ops_internal::mul(ops_internal::sub(x, lo_s), scalar_like_(x, static_cast<double>(bins) / (hi - lo))));
    idx = ops_internal::where(ops_internal::eq(x, hi_s), scalar_like_(x, static_cast<double>(bins - 1)), idx);
    idx = ops_internal::clamp_max(ops_internal::clamp_min(idx, 0.0), static_cast<double>(bins - 1));
    const Series idx_i = idx.to(ScalarType::Int64);
    const Series weights = in_range.to(work);
    hist = ops_internal::scatter_add(pluss::codem::factory::zeros({bins}, work).to(x.platform()), 0, idx_i, weights);
  }

  if (density) {
    const Series total = ops_internal::sum(hist);
    const ::pluss::detail::ResultRead counted;  // the number of values counted
    const double denom_scalar = (self.platform() == Platform::MPS ? static_cast<double>(total.item<float>()) : total.item<double>()) * width;
    if (denom_scalar != 0.0) {
      hist = ops_internal::div(hist, scalar_like_(hist, denom_scalar));
    }
  }
  return {hist, edges};
}

}  // namespace

std::pair<Series, Series> Series::histogram(std::int64_t bins, bool density) const {
  PLUSS_CALL_GUARD();
  ops_internal::PlatformScope platform_scope{platform()};
  return histogram_impl_(*this, bins, /*have_range=*/false, 0.0, 0.0, density);
}

std::pair<Series, Series> Series::histogram(std::int64_t bins, double lo, double hi,
                                           bool density) const {
  PLUSS_CALL_GUARD();
  ops_internal::PlatformScope platform_scope{platform()};
  return histogram_impl_(*this, bins, /*have_range=*/true, lo, hi, density);
}

// ---------------------------------------------------------------------------
// Split family: partition one axis into a list of pieces.
//
// Every piece is a `slice()` view (or a `select()` view for `unbind`), so the
// family shares storage with the input and is differentiable through the same
// reverse-mode wiring basic slicing already carries. `cut_points` is the sorted
// list of interior boundaries along `dim`; `n + 1` pieces are produced for `n`
// cut points (a leading `0` and trailing `size(dim)` are implied).
// ---------------------------------------------------------------------------
namespace {

std::int64_t split_wrap_dim_(const Series& self, std::int64_t dim, const char* op) {
  const std::int64_t nd = self.dim();
  PLUSS_CHECK(nd > 0, std::string(op) + ": cannot split a 0-dim Series");
  if (dim < 0) dim += nd;
  PLUSS_CHECK(dim >= 0 && dim < nd, std::string(op) + ": dim out of range");
  return dim;
}

std::vector<Series> split_at_cut_points_(
    const Series& self, std::int64_t dim, const std::vector<std::int64_t>& cut_points) {
  const std::int64_t n = self.size(dim);
  std::vector<Series> out;
  out.reserve(cut_points.size() + 1);
  std::int64_t start = 0;
  for (const std::int64_t raw : cut_points) {
    std::int64_t cut = raw < 0 ? raw + n : raw;
    cut = std::clamp<std::int64_t>(cut, start, n);
    out.push_back(self.slice(dim, start, cut));
    start = cut;
  }
  out.push_back(self.slice(dim, start, n));
  return out;
}

// Cut points for a fixed piece size (`chunk` / `split(int)` semantics): every
// piece is `piece` long except possibly a shorter final one.
std::vector<std::int64_t> even_cut_points_(std::int64_t n, std::int64_t piece) {
  std::vector<std::int64_t> cuts;
  for (std::int64_t c = piece; c < n; c += piece) cuts.push_back(c);
  return cuts;
}

}  // namespace

std::vector<Series> Series::chunk(std::int64_t chunks, std::int64_t dim) const {
  PLUSS_CALL_GUARD();
  ops_internal::PlatformScope platform_scope{platform()};
  PLUSS_CHECK(chunks > 0, "chunk: chunks must be > 0");
  const std::int64_t d = split_wrap_dim_(*this, dim, "chunk");
  const std::int64_t n = size(d);
  const std::int64_t piece = (n + chunks - 1) / chunks;  // ceil; may yield < chunks pieces
  if (piece == 0) return std::vector<Series>{slice(d, 0, 0)};
  return split_at_cut_points_(*this, d, even_cut_points_(n, piece));
}

std::vector<Series> Series::split(std::int64_t split_size, std::int64_t dim) const {
  PLUSS_CALL_GUARD();
  ops_internal::PlatformScope platform_scope{platform()};
  PLUSS_CHECK(split_size > 0, "split: split_size must be > 0");
  const std::int64_t d = split_wrap_dim_(*this, dim, "split");
  const std::int64_t n = size(d);
  if (n == 0) return std::vector<Series>{slice(d, 0, 0)};
  return split_at_cut_points_(*this, d, even_cut_points_(n, split_size));
}

std::vector<Series> Series::split_with_sizes(
    pluss::msharp::RangeView::Int split_sizes, std::int64_t dim) const {
  PLUSS_CALL_GUARD();
  ops_internal::PlatformScope platform_scope{platform()};
  const std::int64_t d = split_wrap_dim_(*this, dim, "split_with_sizes");
  const std::vector<std::int64_t> sizes_v(split_sizes.begin(), split_sizes.end());
  PLUSS_CHECK(!sizes_v.empty(), "split_with_sizes: expected a non-empty size list");
  std::int64_t total = 0;
  std::vector<std::int64_t> cuts;
  for (const std::int64_t s : sizes_v) {
    PLUSS_CHECK(s >= 0, "split_with_sizes: sizes must be >= 0");
    total += s;
    cuts.push_back(total);
  }
  PLUSS_CHECK(total == size(d),
              "split_with_sizes: sizes must sum to size(dim) (" +
                  std::to_string(total) + " != " + std::to_string(size(d)) + ")");
  cuts.pop_back();  // the trailing boundary is implied
  return split_at_cut_points_(*this, d, cuts);
}

std::vector<Series> Series::split(
    pluss::msharp::RangeView::Int split_sizes, std::int64_t dim) const {
  return split_with_sizes(split_sizes, dim);
}

std::vector<Series> Series::unbind(std::int64_t dim) const {
  PLUSS_CALL_GUARD();
  ops_internal::PlatformScope platform_scope{platform()};
  const std::int64_t d = split_wrap_dim_(*this, dim, "unbind");
  const std::int64_t n = size(d);
  std::vector<Series> out;
  out.reserve(static_cast<std::size_t>(n));
  for (std::int64_t i = 0; i < n; ++i) out.push_back(select(d, i));
  return out;
}

std::vector<Series> Series::tensor_split(std::int64_t sections, std::int64_t dim) const {
  PLUSS_CALL_GUARD();
  ops_internal::PlatformScope platform_scope{platform()};
  PLUSS_CHECK(sections > 0, "tensor_split: sections must be > 0");
  const std::int64_t d = split_wrap_dim_(*this, dim, "tensor_split");
  const std::int64_t n = size(d);
  // Exactly `sections` pieces; the first n%sections are one larger.
  const std::int64_t base = n / sections;
  const std::int64_t rem = n % sections;
  std::vector<std::int64_t> cuts;
  std::int64_t pos = 0;
  for (std::int64_t i = 0; i < sections - 1; ++i) {
    pos += base + (i < rem ? 1 : 0);
    cuts.push_back(pos);
  }
  return split_at_cut_points_(*this, d, cuts);
}

std::vector<Series> Series::tensor_split(
    pluss::msharp::RangeView::Int indices, std::int64_t dim) const {
  PLUSS_CALL_GUARD();
  ops_internal::PlatformScope platform_scope{platform()};
  const std::int64_t d = split_wrap_dim_(*this, dim, "tensor_split");
  const std::vector<std::int64_t> cuts(indices.begin(), indices.end());
  return split_at_cut_points_(*this, d, cuts);
}

namespace {
std::int64_t hvd_split_dim_(const Series& self, const char* op) {
  if (std::string_view(op) == "vsplit") {
    PLUSS_CHECK(self.dim() >= 2, "vsplit: expected input with rank >= 2");
    return 0;
  }
  if (std::string_view(op) == "hsplit") {
    PLUSS_CHECK(self.dim() >= 1, "hsplit: expected input with rank >= 1");
    return self.dim() == 1 ? 0 : 1;
  }
  PLUSS_CHECK(self.dim() >= 3, "dsplit: expected input with rank >= 3");
  return 2;
}
}  // namespace

std::vector<Series> Series::hsplit(std::int64_t sections) const {
  const std::int64_t d = hvd_split_dim_(*this, "hsplit");
  PLUSS_CHECK(size(d) % sections == 0, "hsplit: axis is not divisible by sections");
  return tensor_split(sections, d);
}
std::vector<Series> Series::hsplit(pluss::msharp::RangeView::Int indices) const {
  return tensor_split(indices, hvd_split_dim_(*this, "hsplit"));
}
std::vector<Series> Series::vsplit(std::int64_t sections) const {
  const std::int64_t d = hvd_split_dim_(*this, "vsplit");
  PLUSS_CHECK(size(d) % sections == 0, "vsplit: axis is not divisible by sections");
  return tensor_split(sections, d);
}
std::vector<Series> Series::vsplit(pluss::msharp::RangeView::Int indices) const {
  return tensor_split(indices, hvd_split_dim_(*this, "vsplit"));
}
std::vector<Series> Series::dsplit(std::int64_t sections) const {
  const std::int64_t d = hvd_split_dim_(*this, "dsplit");
  PLUSS_CHECK(size(d) % sections == 0, "dsplit: axis is not divisible by sections");
  return tensor_split(sections, d);
}
std::vector<Series> Series::dsplit(pluss::msharp::RangeView::Int indices) const {
  return tensor_split(indices, hvd_split_dim_(*this, "dsplit"));
}

// `unsafe_*` share pluss's view-based split path; the safety distinction only
// matters for storage-aliasing backends pluss does not expose here.
std::vector<Series> Series::unsafe_chunk(std::int64_t chunks, std::int64_t dim) const {
  return chunk(chunks, dim);
}
std::vector<Series> Series::unsafe_split(std::int64_t split_size, std::int64_t dim) const {
  return split(split_size, dim);
}
std::vector<Series> Series::unsafe_split(pluss::msharp::RangeView::Int split_sizes, std::int64_t dim) const {
  return split_with_sizes(split_sizes, dim);
}
std::vector<Series> Series::unsafe_split_with_sizes(pluss::msharp::RangeView::Int split_sizes, std::int64_t dim) const {
  return split_with_sizes(split_sizes, dim);
}

Series Series::amin(std::int64_t dim, bool keepdim) const {
  PLUSS_CALL_GUARD();
  ops_internal::PlatformScope platform_scope{platform()};
  return ops_internal::amin(*this, dim, keepdim);
}

Series Series::amin(pluss::msharp::RangeView::Int dims, bool keepdim) const {
  PLUSS_CALL_GUARD();
  ops_internal::PlatformScope platform_scope{platform()};
  return fold_reduce_dims_(*this, dims, keepdim,
                           static_cast<Series (Series::*)(std::int64_t, bool) const>(&Series::amin));
}

Series Series::all(std::int64_t dim, bool keepdim) const {
  PLUSS_CALL_GUARD();
  ops_internal::PlatformScope platform_scope{platform()};
  return ops_internal::all(*this, dim, keepdim);
}

Series Series::any(std::int64_t dim, bool keepdim) const {
  PLUSS_CALL_GUARD();
  ops_internal::PlatformScope platform_scope{platform()};
  return ops_internal::any(*this, dim, keepdim);
}

Series Series::mean() const {
  PLUSS_CALL_GUARD();
  ops_internal::PlatformScope platform_scope{platform()};
  return ops_internal::mean(*this);
}


namespace ops_internal {

} // namespace ops_internal

// x.where(condition, y) keeps x where the condition is true and takes y elsewhere.
Series Series::where(const Series& condition, const Series& other) const {
  PLUSS_CALL_GUARD();
  ops_internal::PlatformScope platform_scope{platform()};
  // A Bool receiver with a non-Bool first argument is almost always `mask.where(a, b)` written from habit: here the receiver is the data
  // and the first argument the condition, so the call would silently return the wrong thing.
  PLUSS_CHECK(!(scalar_type() == ScalarType::Bool && condition.scalar_type() != ScalarType::Bool),
              "Series::where: the receiver is a Bool Series, which is the data to keep, but the condition is not Bool. `x.where(condition, y)` "
              "keeps x where the condition is true; to select between two values with a mask write pluss::series::where(mask, a, b).");
  return ops_internal::where(condition, *this, other);
}

Series& Series::where_(const Series& condition, const Series& other) {
  PLUSS_CALL_GUARD();
  ops_internal::PlatformScope platform_scope{platform()};
  Series out = where(condition, other);
  copy_(out);
  return finish_direct_inplace_value_op_(*this);
}

Series Series::where(const Series& condition, double other) const {
  PLUSS_CALL_GUARD();
  ops_internal::PlatformScope platform_scope{platform()};
  // An integer or Bool receiver keeps its dtype for a whole-number replacement and widens to Float64 for a fractional (or
  // non-finite) one, instead of truncating the replacement.
  ScalarType dt = scalar_type();
  if ((dt == ScalarType::Bool || dtype_of(dt).is_integral()) && std::trunc(other) != other) {
    dt = ScalarType::Float32;  // default float type, as in ATen
  }
  Series b = pluss::codem::factory::full({}, other, dt).expand_as(*this);
  return where(condition, b);
}

Series& Series::where_(const Series& condition, double other) {
  PLUSS_CALL_GUARD();
  ops_internal::PlatformScope platform_scope{platform()};
  Series out = where(condition, other);
  copy_(out);
  return *this;
}

Series Series::clamp_min(double min) const {
  PLUSS_CALL_GUARD();
  ops_internal::PlatformScope platform_scope{platform()};
  return ops_internal::clamp_min(*this, min);
}

Series& Series::clamp_min_(double min) {
  PLUSS_CALL_GUARD();
  ops_internal::PlatformScope platform_scope{platform()};
  Series out = clamp_min(min);
  copy_(out);
  return finish_direct_inplace_value_op_(*this);
}

Series Series::clamp_max(double max) const {
  PLUSS_CALL_GUARD();
  ops_internal::PlatformScope platform_scope{platform()};
  return ops_internal::clamp_max(*this, max);
}

Series& Series::clamp_max_(double max) {
  PLUSS_CALL_GUARD();
  ops_internal::PlatformScope platform_scope{platform()};
  Series out = clamp_max(max);
  copy_(out);
  return finish_direct_inplace_value_op_(*this);
}

Series Series::nan_to_num(double nan, double posinf, double neginf) const {
  PLUSS_CALL_GUARD();
  ops_internal::PlatformScope platform_scope{platform()};
  return ops_internal::nan_to_num(*this, nan, posinf, neginf);
}

Series& Series::nan_to_num_(double nan, double posinf, double neginf) {
  PLUSS_CALL_GUARD();
  ops_internal::PlatformScope platform_scope{platform()};
  Series out = nan_to_num(nan, posinf, neginf);
  copy_(out);
  return finish_direct_inplace_value_op_(*this);
}

Series Series::cumsum(std::int64_t dim, bool keepdim) const {
  PLUSS_CALL_GUARD();
  ops_internal::PlatformScope platform_scope{platform()};
  (void)keepdim; // same shape output; keepdim for API parity
  if ((scalar_type() == ScalarType::Bool || (dtype_of(scalar_type()).is_integral() &&
      scalar_type() != ScalarType::Int64 && scalar_type() != ScalarType::UInt64)))  // integer scans return int64, as in ATen
    return this->to(ScalarType::Int64).cumsum(dim, keepdim);
  if (this->dim() == 0 && (dim == 0 || dim == -1)) {  // a 0-d input scans as one element (as ATen)
    return this->reshape(std::vector<std::int64_t>{1}).cumsum(0, keepdim).reshape(std::vector<std::int64_t>{});
  }
  Series a = is_contiguous() ? *this : contiguous();
  if (platform() == Platform::MPS && a.scalar_type() == ScalarType::Complex64) {
    // No native complex scan: the sum is linear, so scan the real and imaginary parts separately and recombine.
    const Series imag_unit = pluss::series::complex(pluss::codem::factory::zeros({}, ScalarType::Float32), pluss::codem::factory::ones({}, ScalarType::Float32)).to(platform());
    const Series re = a.real().contiguous().cumsum(dim);
    const Series im = a.imag().contiguous().cumsum(dim);
    Series out = re.to(ScalarType::Complex64).add(im.to(ScalarType::Complex64).mul(imag_unit));
    maybe_link_unary_op_(out, *this, "cumsum", [dim](const Series& out_sens) {
      return reverse_dim_(reverse_dim_(out_sens, dim).cumsum(dim), dim);
    });
    return out;
  }
  if (platform() == Platform::MPS && native::mps::supports_cumsum_dim(a.scalar_type())) {
    Series out = pluss::codem::factory::empty(a.sizes(), a.scalar_type(), platform());
    native::mps::cumsum_dim(a, dim, out);
    maybe_link_unary_op_(out, *this, "cumsum", [dim](const Series& out_sens) {
      return reverse_dim_(reverse_dim_(out_sens, dim).cumsum(dim), dim);
    });
    return out;
  }
  if (platform() == Platform::CUDA) {
    const bool native_enabled = native::cuda::native_scan_enabled();
    const bool native_strict = native::cuda::native_scan_strict();
    const bool route_supported = native::cuda::supports_cumsum_scan(a, dim);
    return cuda_device_or_bridge_(
        "cumsum",
        [&]() -> Series {
          Series r = pluss::codem::factory::empty(a.sizes(), a.scalar_type(), platform());
          if (!native::cuda::run_scan(a, dim, /*product=*/false, r)) return pluss::series::undefined();
          maybe_link_unary_op_(r, *this, "cumsum", [dim](const Series& out_sens) {
            return reverse_dim_(reverse_dim_(out_sens, dim).cumsum(dim), dim);
          });
          return r;
        },
        [&]() {
          Series out = pluss::codem::factory::empty(a.sizes(), a.scalar_type(), platform());
          native::cpu::cumsum_dim(a, dim, out);
          maybe_link_unary_op_(out, *this, "cumsum", [dim](const Series& out_sens) {
            return reverse_dim_(reverse_dim_(out_sens, dim).cumsum(dim), dim);
          });
          return out;
        });
  }
  require_backend_dispatch_supported_(platform(), "cumsum");
  Series out = pluss::codem::factory::empty(a.sizes(), a.scalar_type(), platform());
  native::cpu::cumsum_dim(a, dim, out);
  maybe_link_unary_op_(out, *this, "cumsum", [dim](const Series& out_sens) {
    return reverse_dim_(reverse_dim_(out_sens, dim).cumsum(dim), dim);
  });
  return out;
}



Series& Series::cumsum_(std::int64_t dim, bool keepdim) {
  PLUSS_CALL_GUARD();
  ops_internal::PlatformScope platform_scope{platform()};
  Series out = cumsum(dim, keepdim);
  copy_(out);
  return *this;
}

// trapezoid()/cumulative_trapezoid(): composite (no native kernel, no
// PlatformScope/CALL_GUARD needed of their own -- every op they call
// already handles its own platform dispatch and autodiff linkage). Reuses
// split_wrap_dim_ (already shared by the chunk/split/unbind/tensor_split
// family above) for negative-dim normalization rather than adding a
// parallel helper.
static Series trapezoid_broadcast_x_(const Series& x, const Series& y, std::int64_t dim) {
  if (x.dim() == y.dim()) return x;
  PLUSS_CHECK(x.dim() == 1, "trapezoid: x must either match y's rank or be 1-D");
  std::vector<std::int64_t> shape(static_cast<std::size_t>(y.dim()), 1);
  shape[static_cast<std::size_t>(dim)] = x.numel();
  return x.reshape(shape);
}

// Per-interval trapezoidal contribution (dx_i * (y_i + y_{i+1}) / 2) --
// the shared building block for both trapezoid() (sum it) and
// cumulative_trapezoid() (cumsum it).
static Series trapezoid_terms_(const Series& y, const Series& dx, std::int64_t dim) {
  const std::int64_t n = y.sizes()[static_cast<std::size_t>(dim)];
  const Series y_front = y.slice(dim, 0, n - 1);
  const Series y_back = y.slice(dim, 1, n);
  return dx.mul(y_front.add(y_back)).mul(0.5);
}

static Series trapezoid_terms_from_x_(const Series& y, const Series& x, std::int64_t dim) {
  const Series x_b = trapezoid_broadcast_x_(x, y, dim);
  const Series dx = x_b.diff(1, dim);
  return trapezoid_terms_(y, dx, dim);
}

static Series trapezoid_terms_from_dx_(const Series& y, double dx_value, std::int64_t dim) {
  const std::int64_t n = y.sizes()[static_cast<std::size_t>(dim)];
  const Series y_front = y.slice(dim, 0, n - 1);
  const Series y_back = y.slice(dim, 1, n);
  return y_front.add(y_back).mul(0.5 * dx_value);
}

Series Series::SeriesAntidiffProxy::trapezoid(const Series& x, std::int64_t dim) const {
  PLUSS_CHECK(self().defined(), "trapezoid: expected defined Series");
  PLUSS_CHECK(x.defined(), "trapezoid: expected defined x");
  const std::int64_t d = split_wrap_dim_(self(), dim, "trapezoid");
  return trapezoid_terms_from_x_(self(), x, d).sum(d);
}

Series Series::SeriesAntidiffProxy::trapezoid(double dx, std::int64_t dim) const {
  PLUSS_CHECK(self().defined(), "trapezoid: expected defined Series");
  const std::int64_t d = split_wrap_dim_(self(), dim, "trapezoid");
  return trapezoid_terms_from_dx_(self(), dx, d).sum(d);
}

Series Series::SeriesAntidiffProxy::cumulative_trapezoid(const Series& x, std::int64_t dim) const {
  PLUSS_CHECK(self().defined(), "cumulative_trapezoid: expected defined Series");
  PLUSS_CHECK(x.defined(), "cumulative_trapezoid: expected defined x");
  const std::int64_t d = split_wrap_dim_(self(), dim, "cumulative_trapezoid");
  return trapezoid_terms_from_x_(self(), x, d).cumsum(d);
}

Series Series::SeriesAntidiffProxy::cumulative_trapezoid(double dx, std::int64_t dim) const {
  PLUSS_CHECK(self().defined(), "cumulative_trapezoid: expected defined Series");
  const std::int64_t d = split_wrap_dim_(self(), dim, "cumulative_trapezoid");
  return trapezoid_terms_from_dx_(self(), dx, d).cumsum(d);
}



static void bind_cumprod_backward_(
    const Series& out,
    const Series& input,
    std::int64_t dim) {
  if (!series_tape::recording_enabled() || !series_tape::tracks_slope(input)) return;
  auto link = std::make_shared<series_tape::SourceLink>();
  link->op_name = "cumprod";
  link->parents = {input};
  link->propagate = [input, dim](const Series& out_sens) {
    series_tape::DisableGrad no_grad;
    const auto shape = std::vector<std::int64_t>(input.sizes().begin(), input.sizes().end());
    const auto n = shape[static_cast<std::size_t>(dim)];
    std::int64_t outer = 1;
    std::int64_t inner = 1;
    for (std::int64_t d = 0; d < dim; ++d) outer *= shape[static_cast<std::size_t>(d)];
    for (std::int64_t d = dim + 1; d < input.dim(); ++d) inner *= shape[static_cast<std::size_t>(d)];

    Series grad = pluss::series::undefined();
    if (complex_scalar_type_(input.scalar_type())) {
      require_backend_dispatch_supported_(input.platform(), "cumprod backward (complex)");
      const Series x = input.to(Platform::CPU, ScalarType::Complex128).contiguous();
      const Series sens = out_sens.to(Platform::CPU, ScalarType::Complex128).contiguous();
      grad = pluss::codem::factory::zeros(shape, ScalarType::Complex128, Platform::CPU);
      const auto* xp = reinterpret_cast<const Complex128*>(x.raw_data());
      const auto* gp = reinterpret_cast<const Complex128*>(sens.raw_data());
      auto* destination = reinterpret_cast<Complex128*>(grad.raw_mutable_data());
      std::vector<Complex128> prefix(static_cast<std::size_t>(n + 1));
      for (std::int64_t o = 0; o < outer; ++o) {
        for (std::int64_t lane = 0; lane < inner; ++lane) {
          prefix[0] = Complex128(1.0, 0.0);
          for (std::int64_t k = 0; k < n; ++k) {
            const auto offset = (o * n + k) * inner + lane;
            prefix[static_cast<std::size_t>(k + 1)] =
                prefix[static_cast<std::size_t>(k)] * xp[offset];
          }
          for (std::int64_t j = 0; j < n; ++j) {
            Complex128 suffix(1.0, 0.0);
            const auto output_offset = (o * n + j) * inner + lane;
            for (std::int64_t i = j; i >= 0; --i) {
              const auto input_offset = (o * n + i) * inner + lane;
              destination[input_offset] += gp[output_offset] * std::conj(
                  prefix[static_cast<std::size_t>(i)] * suffix);
              suffix *= xp[input_offset];
            }
          }
        }
      }
    } else {
      const Series x = input.to(Platform::CPU, ScalarType::Float64).contiguous();
      const Series sens = out_sens.to(Platform::CPU, ScalarType::Float64).contiguous();
      grad = pluss::codem::factory::zeros(shape, ScalarType::Float64, Platform::CPU);
      const auto* xp = reinterpret_cast<const double*>(x.raw_data());
      const auto* gp = reinterpret_cast<const double*>(sens.raw_data());
      auto* destination = reinterpret_cast<double*>(grad.raw_mutable_data());
      std::vector<double> prefix(static_cast<std::size_t>(n + 1));
      for (std::int64_t o = 0; o < outer; ++o) {
        for (std::int64_t lane = 0; lane < inner; ++lane) {
          prefix[0] = 1.0;
          for (std::int64_t k = 0; k < n; ++k) {
            const auto offset = (o * n + k) * inner + lane;
            prefix[static_cast<std::size_t>(k + 1)] =
                prefix[static_cast<std::size_t>(k)] * xp[offset];
          }
          for (std::int64_t j = 0; j < n; ++j) {
            double suffix = 1.0;
            const auto output_offset = (o * n + j) * inner + lane;
            for (std::int64_t i = j; i >= 0; --i) {
              const auto input_offset = (o * n + i) * inner + lane;
              destination[input_offset] +=
                  gp[output_offset] * prefix[static_cast<std::size_t>(i)] * suffix;
              suffix *= xp[input_offset];
            }
          }
        }
      }
    }
    if (grad.scalar_type() != input.scalar_type()) grad = grad.to(input.scalar_type());
    if (grad.platform() != input.platform()) grad = grad.to(input.platform(), input.scalar_type());
    series_tape::accumulate_sensitivity(input, grad);
  };
  series_tape::bind_source_link(out, std::move(link));
}

Series Series::cumprod(std::int64_t dim, bool keepdim) const {
  PLUSS_CALL_GUARD();
  ops_internal::PlatformScope platform_scope{platform()};
  (void)keepdim;
  if ((scalar_type() == ScalarType::Bool || (dtype_of(scalar_type()).is_integral() &&
      scalar_type() != ScalarType::Int64 && scalar_type() != ScalarType::UInt64)))  // integer scans return int64, as in ATen
    return this->to(ScalarType::Int64).cumprod(dim, keepdim);
  if (this->dim() == 0 && (dim == 0 || dim == -1)) {  // a 0-d input scans as one element (as ATen)
    return this->reshape(std::vector<std::int64_t>{1}).cumprod(0, keepdim).reshape(std::vector<std::int64_t>{});
  }
  if (dim < 0) dim += this->dim();
  PLUSS_CHECK(dim >= 0 && dim < this->dim(), "cumprod: dim out of range");
  Series a = is_contiguous() ? *this : contiguous();
  Series out = pluss::series::undefined();
  if (platform() == Platform::MPS && native::mps::supports_cumprod_dim(a.scalar_type())) {
    out = pluss::codem::factory::empty(a.sizes(), a.scalar_type(), platform());
    native::mps::cumprod_dim(a, dim, out);
  } else if (platform() == Platform::MPS && a.scalar_type() == ScalarType::Complex64 && a.sizes()[dim] > 0) {
    // No complex scan kernel: running product over the slices along `dim`.
    std::vector<Series> rows;
    Series acc = a.select(dim, 0).contiguous();
    rows.push_back(acc.unsqueeze(dim));
    for (std::int64_t k = 1; k < a.sizes()[dim]; ++k) {
      acc = acc.mul(a.select(dim, k).contiguous());
      rows.push_back(acc.unsqueeze(dim));
    }
    std::vector<Series> rest(rows.begin() + 1, rows.end());
    out = rest.empty() ? rows[0] : rows[0].unite(pluss::msharp::RangeView::Of<Series>(rest), dim);
  } else if (platform() == Platform::CUDA) {
    const bool native_enabled = native::cuda::native_scan_enabled();
    const bool native_strict = native::cuda::native_scan_strict();
    const bool route_supported = native::cuda::supports_cumprod_scan(a, dim);
    out = cuda_device_or_bridge_(
        "cumprod",
        [&]() -> Series {
          Series r = pluss::codem::factory::empty(a.sizes(), a.scalar_type(), platform());
          return native::cuda::run_scan(a, dim, /*product=*/true, r) ? r : pluss::series::undefined();
        },
        [&]() {
          Series out = pluss::codem::factory::empty(a.sizes(), a.scalar_type(), platform());
          native::cpu::cumprod_dim(a, dim, out);
          return out;
        });
  } else {
    require_backend_dispatch_supported_(platform(), "cumprod");
    out = pluss::codem::factory::empty(a.sizes(), a.scalar_type(), platform());
    native::cpu::cumprod_dim(a, dim, out);
  }
  bind_cumprod_backward_(out, *this, dim);
  return out;
}



Series& Series::cumprod_(std::int64_t dim, bool keepdim) {
  PLUSS_CALL_GUARD();
  ops_internal::PlatformScope platform_scope{platform()};
  Series out = cumprod(dim, keepdim);
  copy_(out);
  return *this;
}



Series Series::clamp_min(const Series& min) const {
  PLUSS_CALL_GUARD();
  ops_internal::PlatformScope platform_scope{platform()};
  // broadcast min against self
  Series m = (min.scalar_type()==scalar_type()) ? min : min.to(scalar_type());
  // Take the floor where self is below it, self elsewhere.
  Series cond = this->lt(m);
  return ops_internal::where(cond, m, *this);
}
Series& Series::clamp_min_(const Series& min) {
  PLUSS_CALL_GUARD();
  ops_internal::PlatformScope platform_scope{platform()};
  Series out = clamp_min(min);
  copy_(out);
  return *this;
}


Series Series::clamp_max(const Series& max) const {
  PLUSS_CALL_GUARD();
  ops_internal::PlatformScope platform_scope{platform()};
  Series m = (max.scalar_type()==scalar_type()) ? max : max.to(scalar_type());
  // Take the ceiling where self is above it, self elsewhere.
  Series cond = this->gt(m);
  return ops_internal::where(cond, m, *this);
}
Series& Series::clamp_max_(const Series& max) {
  PLUSS_CALL_GUARD();
  ops_internal::PlatformScope platform_scope{platform()};
  Series out = clamp_max(max);
  copy_(out);
  return *this;
}


Series Series::scatter_reduce_sum(std::int64_t dim, const Series& index, const Series& src, bool include_self) const {
  PLUSS_CALL_GUARD();
  ops_internal::PlatformScope platform_scope{platform()};
  return ops_internal::scatter_reduce(*this, dim, index, src, "sum", include_self);
}
Series Series::scatter_reduce_amax(std::int64_t dim, const Series& index, const Series& src, bool include_self) const {
  PLUSS_CALL_GUARD();
  ops_internal::PlatformScope platform_scope{platform()};
  return ops_internal::scatter_reduce(*this, dim, index, src, "amax", include_self);
}
Series Series::scatter_reduce_amin(std::int64_t dim, const Series& index, const Series& src, bool include_self) const {
  PLUSS_CALL_GUARD();
  ops_internal::PlatformScope platform_scope{platform()};
  return ops_internal::scatter_reduce(*this, dim, index, src, "amin", include_self);
}
Series Series::scatter_reduce_sum(std::int64_t dim, const Series& index, const Series& src, bool include_self, double initial_scalar) const {
  PLUSS_CALL_GUARD();
  ops_internal::PlatformScope platform_scope{platform()};
  return ops_internal::scatter_reduce(*this, dim, index, src, "sum", include_self, true, initial_scalar);
}
Series Series::scatter_reduce_amax(std::int64_t dim, const Series& index, const Series& src, bool include_self, double initial_scalar) const {
  PLUSS_CALL_GUARD();
  ops_internal::PlatformScope platform_scope{platform()};
  return ops_internal::scatter_reduce(*this, dim, index, src, "amax", include_self, true, initial_scalar);
}
Series Series::scatter_reduce_amin(std::int64_t dim, const Series& index, const Series& src, bool include_self, double initial_scalar) const {
  PLUSS_CALL_GUARD();
  ops_internal::PlatformScope platform_scope{platform()};
  return ops_internal::scatter_reduce(*this, dim, index, src, "amin", include_self, true, initial_scalar);
}

namespace {

bool grouped_numeric_dtype_(const Series& values) {
  const auto dt = values.dtype();
  return dt.scalar == ScalarType::Bool || dt.is_integral() || dt.is_floating();
}

ScalarType grouped_compute_dtype_(Platform platform) {
  // Metal has no float64; the CPU and CUDA accumulate in double.
  return platform == Platform::MPS ? ScalarType::Float32 : ScalarType::Float64;
}

void require_grouped_reduce_args_(
    const Series& values,
    const Series& group_ids,
    std::int64_t group_count,
    std::string_view where) {
  PLUSS_CHECK(values.defined(), std::string(where) + ": values Series is undefined");
  PLUSS_CHECK(group_ids.defined(), std::string(where) + ": group_ids Series is undefined");
  PLUSS_CHECK(values.dim() == 1, std::string(where) + ": values must be 1D");
  PLUSS_CHECK(group_ids.dim() == 1, std::string(where) + ": group_ids must be 1D");
  PLUSS_CHECK(group_ids.numel() == values.numel(),
              std::string(where) + ": group_ids length must match values length");
  PLUSS_CHECK(group_count >= 0, std::string(where) + ": group_count must be non-negative");
  if (group_ids.numel() > 0) {
    // Reject negative and >= group_count ids up front. Without this the
    // scatter-backed reductions would treat a negative id as an offset from the
    // end and silently fold it into the wrong group.
    const Series ids64 = group_ids.scalar_type() == ScalarType::Int64
                             ? group_ids
                             : group_ids.to(ScalarType::Int64);
    const std::int64_t lo = ids64.min().item<std::int64_t>();
    const std::int64_t hi = ids64.max().item<std::int64_t>();
    PLUSS_CHECK(lo >= 0 && hi < group_count,
                std::string(where) + ": group id out of range; expected every id in [0, " +
                    std::to_string(group_count) + ")");
  }
}

Series grouped_ids_on_(const Series& group_ids, Platform platform) {
  Series ids = group_ids;
  if (ids.platform() != platform || ids.scalar_type() != ScalarType::Int64) {
    ids = ids.to(platform, ScalarType::Int64);
  }
  return ids;
}

Series grouped_values_on_(const Series& values, Platform platform) {
  return values.to(platform, grouped_compute_dtype_(platform));
}

} // namespace

Series Series::grouped_count(const Series& group_ids, std::int64_t group_count) const {
  PLUSS_CALL_GUARD();
  ops_internal::PlatformScope platform_scope{platform()};
  require_grouped_reduce_args_(*this, group_ids, group_count, "Series::grouped_count");
  const auto ids = grouped_ids_on_(group_ids, platform());
  const auto compute_dtype = grouped_compute_dtype_(platform());
  const auto ones = pluss::codem::factory::ones({numel()}, compute_dtype, platform());
  auto counts = pluss::codem::factory::zeros({group_count}, compute_dtype, platform()).scatter_add(0, ids, ones);
  return counts.to(ScalarType::Int64);
}

Series Series::grouped_sum(const Series& group_ids, std::int64_t group_count) const {
  PLUSS_CALL_GUARD();
  ops_internal::PlatformScope platform_scope{platform()};
  require_grouped_reduce_args_(*this, group_ids, group_count, "Series::grouped_sum");
  PLUSS_CHECK(grouped_numeric_dtype_(*this),
              "Series::grouped_sum: values must be bool, integral, or floating");
  const auto ids = grouped_ids_on_(group_ids, platform());
  const auto values = grouped_values_on_(*this, platform());
  if (platform() == Platform::CPU && values.scalar_type() == ScalarType::Float64) {
    // Each group's total keeps a running correction (Neumaier), so a sum of millions of cents stays exact to the cent.
    const auto ids_flat = ids.contiguous();
    const auto values_flat = values.contiguous();
    const auto* id_data = reinterpret_cast<const std::int64_t*>(ids_flat.raw_data());
    const auto* value_data = reinterpret_cast<const double*>(values_flat.raw_data());
    std::vector<double> total(static_cast<std::size_t>(group_count), 0.0);
    std::vector<double> lost(static_cast<std::size_t>(group_count), 0.0);
    const auto count = values_flat.numel();
    for (std::int64_t row = 0; row < count; ++row) {
      const auto at = static_cast<std::size_t>(id_data[row]);
      const double value = value_data[row];
      const double next = total[at] + value;
      lost[at] += std::abs(total[at]) >= std::abs(value) ? (total[at] - next) + value : (value - next) + total[at];
      total[at] = next;
    }
    for (std::size_t g = 0; g < total.size(); ++g) total[g] += lost[g];
    auto out = pluss::codem::factory::zeros({group_count}, ScalarType::Float64, Platform::CPU);
    std::copy(total.begin(), total.end(), reinterpret_cast<double*>(out.raw_data()));
    return out;
  }
  return pluss::codem::factory::zeros({group_count}, values.scalar_type(), platform()).scatter_add(0, ids, values);
}

Series Series::grouped_mean(const Series& group_ids, std::int64_t group_count) const {
  PLUSS_CALL_GUARD();
  ops_internal::PlatformScope platform_scope{platform()};
  auto sums = grouped_sum(group_ids, group_count);
  auto counts = grouped_count(group_ids, group_count).to(sums.scalar_type());
  if (counts.platform() != sums.platform()) {
    counts = counts.to(sums.platform());
  }
  return sums / counts;
}

Series Series::grouped_var(
    const Series& group_ids,
    std::int64_t group_count,
    std::int64_t ddof) const {
  PLUSS_CALL_GUARD();
  ops_internal::PlatformScope platform_scope{platform()};
  PLUSS_CHECK(ddof >= 0, "Series::grouped_var: ddof must be non-negative");
  require_grouped_reduce_args_(*this, group_ids, group_count, "Series::grouped_var");
  PLUSS_CHECK(grouped_numeric_dtype_(*this),
              "Series::grouped_var: values must be bool, integral, or floating");
  const auto ids = grouped_ids_on_(group_ids, platform());
  const auto values = grouped_values_on_(*this, platform());
  auto counts = grouped_count(group_ids, group_count).to(values.scalar_type());
  if (counts.platform() != values.platform()) {
    counts = counts.to(values.platform());
  }
  auto sums = pluss::codem::factory::zeros({group_count}, values.scalar_type(), platform()).scatter_add(0, ids, values);
  // Two passes (deviations from the group mean) so a large common offset does not cancel the variance away.
  const auto means = sums / counts;
  const auto dev = values - means.index_select(0, ids);
  const auto dev_sq = pluss::codem::factory::zeros({group_count}, values.scalar_type(), platform()).scatter_add(0, ids, dev * dev);
  const auto denom = counts - static_cast<double>(ddof);
  // A group with no more members than ddof has no variance estimate: NaN.
  return (dev_sq / denom).where(denom.gt(0.0), std::numeric_limits<double>::quiet_NaN());
}

Series Series::grouped_std(
    const Series& group_ids,
    std::int64_t group_count,
    std::int64_t ddof) const {
  PLUSS_CALL_GUARD();
  ops_internal::PlatformScope platform_scope{platform()};
  return grouped_var(group_ids, group_count, ddof).sqrt();
}

Series Series::grouped_min(const Series& group_ids, std::int64_t group_count) const {
  PLUSS_CALL_GUARD();
  ops_internal::PlatformScope platform_scope{platform()};
  require_grouped_reduce_args_(*this, group_ids, group_count, "Series::grouped_min");
  PLUSS_CHECK(grouped_numeric_dtype_(*this),
              "Series::grouped_min: values must be bool, integral, or floating");
  const auto ids = grouped_ids_on_(group_ids, platform());
  const auto values = grouped_values_on_(*this, platform());
  return pluss::codem::factory::full({group_count}, std::numeric_limits<double>::infinity(),
                      values.scalar_type(), platform())
      .scatter_reduce(0, ids, values, "amin", true);
}

Series Series::grouped_max(const Series& group_ids, std::int64_t group_count) const {
  PLUSS_CALL_GUARD();
  ops_internal::PlatformScope platform_scope{platform()};
  require_grouped_reduce_args_(*this, group_ids, group_count, "Series::grouped_max");
  PLUSS_CHECK(grouped_numeric_dtype_(*this),
              "Series::grouped_max: values must be bool, integral, or floating");
  const auto ids = grouped_ids_on_(group_ids, platform());
  const auto values = grouped_values_on_(*this, platform());
  return pluss::codem::factory::full({group_count}, -std::numeric_limits<double>::infinity(),
                      values.scalar_type(), platform())
      .scatter_reduce(0, ids, values, "amax", true);
}

// A group's values sorted: by value, then stably by group, so equal values keep their row order.
struct GroupedOrder_ {
  Series order, ids, values, counts, offsets;
};

GroupedOrder_ sort_groups_(const Series& values, const Series& group_ids, std::int64_t group_count) {
  const Platform where = values.platform();
  const Series flat = values.detach().reshape({values.numel()}).contiguous();
  const Series keys = flat.to(flat.scalar_type() == ScalarType::Bool ? ScalarType::UInt8 : flat.scalar_type());
  const Series ids = group_ids.to(where).to(ScalarType::Int64).reshape({values.numel()}).contiguous();
  Series order = keys.argsort(0, false, true).contiguous();
  order = order.index_select(0, ids.index_select(0, order).contiguous().argsort(0, false, true)).contiguous();
  GroupedOrder_ out;
  out.order = order;
  out.ids = ids.index_select(0, order).contiguous();
  out.values = flat.index_select(0, order).contiguous();
  out.counts = ops_internal::bincount(ids, group_count).to(ScalarType::Int64).contiguous();
  out.offsets = out.counts.cumsum(0).sub(out.counts).contiguous();
  return out;
}

ScalarType grouped_work_dtype_(Platform where) {
  return where == Platform::MPS ? ScalarType::Float32 : ScalarType::Float64;
}

// values[at] for each group, in the work dtype; NaN for a group with no rows.
Series pick_per_group_(const GroupedOrder_& sorted, const Series& at) {
  const Series safe = at.clamp(0, static_cast<double>(sorted.values.numel() - 1)).to(ScalarType::Int64).contiguous();
  const Series picked = sorted.values.index_select(0, safe).to(grouped_work_dtype_(at.platform())).contiguous();
  const Series none = pluss::series::full_like(picked, std::numeric_limits<double>::quiet_NaN(), picked.scalar_type());
  return ops_internal::where(sorted.counts.gt(0), picked, none).contiguous();
}

// The lower and upper middle value of every group (the same value for an odd-sized one).
std::pair<Series, Series> grouped_median_bounds_device_(const Series& values, const Series& group_ids, std::int64_t group_count) {
  if (values.numel() == 0) {
    const Series none = pluss::codem::factory::full({group_count}, std::numeric_limits<double>::quiet_NaN(),
                                                    grouped_work_dtype_(values.platform()), values.platform());
    return {none, none};
  }
  const GroupedOrder_ sorted = sort_groups_(values, group_ids, group_count);
  const Series two = scalar_like_(sorted.counts, 2.0);
  const Series lower = sorted.offsets.add(sorted.counts.sub(scalar_like_(sorted.counts, 1.0)).floor_divide(two));
  const Series upper = sorted.offsets.add(sorted.counts.floor_divide(two));
  return {pick_per_group_(sorted, lower), pick_per_group_(sorted, upper)};
}

Series grouped_median_device_(const Series& values, const Series& group_ids, std::int64_t group_count) {
  const auto [lower, upper] = grouped_median_bounds_device_(values, group_ids, group_count);
  return lower.add(upper).mul(0.5);
}

// The most frequent value of each group; among equally frequent ones, the one seen first.
Series grouped_mode_device_(const Series& values, const Series& group_ids, std::int64_t group_count) {
  const Platform where = values.platform();
  const ScalarType work = grouped_work_dtype_(where);
  if (values.numel() == 0) {
    return pluss::codem::factory::full({group_count}, std::numeric_limits<double>::quiet_NaN(), work, where);
  }
  const GroupedOrder_ sorted = sort_groups_(values, group_ids, group_count);
  const std::int64_t n = sorted.values.numel();
  const Series value_starts = starts_of_runs_(sorted.values);
  const Series group_starts = starts_of_runs_(sorted.ids);
  const Series starts = value_starts.add(group_starts).gt(0).to(ScalarType::Int64).contiguous();
  const std::int64_t runs = [&] {
    const ::pluss::detail::ResultRead size;  // how many runs of equal values there are
    return starts.sum().item<std::int64_t>();
  }();
  const Series run = starts.cumsum(0).sub(scalar_like_(starts, 1.0)).contiguous();
  const Series begin = nonzero(starts).reshape({runs}).to(ScalarType::Int64).contiguous();
  const Series length = bincount(run, runs).to(ScalarType::Int64).contiguous();
  const Series first_row = sorted.order.index_select(0, begin).contiguous();
  const Series run_group = sorted.ids.index_select(0, begin).contiguous();
  // Order the runs by group, then longest first, then earliest row: the first run of each group is its mode.
  Series best = first_row.argsort(0, false, true).contiguous();
  const Series shortness = scalar_like_(length, static_cast<double>(n)).sub(length).contiguous();
  best = best.index_select(0, shortness.index_select(0, best).contiguous().argsort(0, false, true)).contiguous();
  best = best.index_select(0, run_group.index_select(0, best).contiguous().argsort(0, false, true)).contiguous();
  const Series run_counts = bincount(run_group, group_count).to(ScalarType::Int64).contiguous();
  const Series head = run_counts.cumsum(0).sub(run_counts).clamp(0, static_cast<double>(runs - 1))
                          .to(ScalarType::Int64).contiguous();
  const Series chosen = begin.index_select(0, best.index_select(0, head).contiguous()).contiguous();
  return pick_per_group_(sorted, chosen);
}

Series Series::grouped_median(const Series& group_ids, std::int64_t group_count) const {
  PLUSS_CALL_GUARD();
  ops_internal::PlatformScope platform_scope{platform()};
  require_grouped_reduce_args_(*this, group_ids, group_count, "Series::grouped_median");
  PLUSS_CHECK(grouped_numeric_dtype_(*this),
              "Series::grouped_median: values must be bool, integral, or floating");
  const bool host = platform() == Platform::CPU;
  const auto values_cpu = host ? contiguous() : Series{};
  const auto ids_cpu = host ? group_ids.to(Platform::CPU, ScalarType::Int64).contiguous() : Series{};
  const Series out = host ? native::cpu::grouped_median(values_cpu, ids_cpu, group_count)
                          : grouped_median_device_(*this, group_ids, group_count);

  if (!series_tape::recording_enabled() || !series_tape::tracks_slope(*this)) return out;

  // Same value-equality-mask technique as grouped_mode/median_flat_impl, but
  // grouped_median averages TWO order statistics for an even-sized group
  // (unlike plain median()'s single-element rule), so
  // the mask is applied once per bound, each carrying half the incoming
  // gradient, and summed. For an odd-sized group the two bounds are the same
  // value, so the two half-weighted masks recombine into exactly the single
  // full-weight mask median_flat_impl itself would use. Bounds are
  // recomputed fresh from the already-detached `values_cpu`/`ids_cpu` via
  // grouped_median_bounds (an independent reselection, not a read-back from
  // `out_cpu`), so this is correct however many times `.reverse()` runs.
  const Series self_copy = *this;
  const Series values = detach().contiguous();
  const Series ids = group_ids.to(platform(), ScalarType::Int64).contiguous();
  auto link = std::make_shared<series_tape::SourceLink>();
  link->op_name = "grouped_median";
  link->parents = {self_copy};
  link->propagate = [self_copy, values, ids, group_count](const Series& out_sens) {
    const auto [lower, upper] = values.platform() == Platform::CPU
                                    ? native::cpu::grouped_median_bounds(values, ids, group_count)
                                    : grouped_median_bounds_device_(values, ids, group_count);
    const Series lower_mask = ops_internal::eq(values, lower.to(values.scalar_type()).index_select(0, ids)).to(values.scalar_type());
    const Series upper_mask = ops_internal::eq(values, upper.to(values.scalar_type()).index_select(0, ids)).to(values.scalar_type());
    const Series lower_counts = lower_mask.grouped_sum(ids, group_count).index_select(0, ids);
    const Series upper_counts = upper_mask.grouped_sum(ids, group_count).index_select(0, ids);
    const Series sens = out_sens.to(values.platform(), values.scalar_type()).index_select(0, ids);
    Series grad = ops_internal::add(ops_internal::div(ops_internal::mul(lower_mask, sens), lower_counts),
                                    ops_internal::div(ops_internal::mul(upper_mask, sens), upper_counts))
                      .mul(0.5);
    if (grad.scalar_type() != self_copy.scalar_type()) grad = grad.to(self_copy.scalar_type());
    series_tape::accumulate_sensitivity(self_copy, grad);
  };
  series_tape::bind_source_link(out, std::move(link));
  return out;
}

Series Series::grouped_mode(const Series& group_ids, std::int64_t group_count) const {
  PLUSS_CALL_GUARD();
  ops_internal::PlatformScope platform_scope{platform()};
  require_grouped_reduce_args_(*this, group_ids, group_count, "Series::grouped_mode");
  PLUSS_CHECK(grouped_numeric_dtype_(*this),
              "Series::grouped_mode: values must be bool, integral, or floating");
  const bool host = platform() == Platform::CPU;
  const auto values_cpu = host ? contiguous() : Series{};
  const auto ids_cpu = host ? group_ids.to(Platform::CPU, ScalarType::Int64).contiguous() : Series{};
  const Series out = host ? native::cpu::grouped_mode(values_cpu, ids_cpu, group_count)
                          : grouped_mode_device_(*this, group_ids, group_count);

  if (!series_tape::recording_enabled() || !series_tape::tracks_slope(*this)) return out;

  // Each group's mode is its single most-frequent value -- a discrete,
  // non-smooth selection with no established convention.
  // Route gradient to every element that equals its OWN group's
  // winning value, split evenly among ties within that group: the same
  // value-equality-mask technique median_flat_impl (Invoke.cpp) uses for
  // plain median(), generalized to per-group scope via index_select (route
  // each element to its own group's mode value/count) + grouped_sum (count
  // ties within a group). Recomputed fresh from `values_cpu`/`ids_cpu`
  // (CPU copies of already-detached data, not the tracked receiver) so this
  // is correct however many times `.reverse()` runs.
  const Series self_copy = *this;
  const Series values = detach().contiguous();
  const Series ids = group_ids.to(platform(), ScalarType::Int64).contiguous();
  const Series modes = out.detach();
  auto link = std::make_shared<series_tape::SourceLink>();
  link->op_name = "grouped_mode";
  link->parents = {self_copy};
  link->propagate = [self_copy, values, ids, modes, group_count](const Series& out_sens) {
    const Series mask = ops_internal::eq(values, modes.to(values.scalar_type()).index_select(0, ids));
    const Series weights = mask.to(values.scalar_type());
    const Series counts = weights.grouped_sum(ids, group_count).index_select(0, ids);
    const Series sens = out_sens.to(values.platform(), values.scalar_type()).index_select(0, ids);
    Series grad = ops_internal::div(ops_internal::mul(weights, sens), counts);
    if (grad.scalar_type() != self_copy.scalar_type()) grad = grad.to(self_copy.scalar_type());
    series_tape::accumulate_sensitivity(self_copy, grad);
  };
  series_tape::bind_source_link(out, std::move(link));
  return out;
}

} // namespace pluss::codem::ops_internal

// For the notebook engine (it does not link this library; it finds this by name once the library is loaded): asks long
// library work to stop (on = 1) or clears the request (on = 0). It only stores a flag, so a signal handler may call it.
extern "C" __attribute__((visibility("default"))) void pluss_request_stop(int on) {
  pluss::msharp::stop_requested_flag().store(on != 0, std::memory_order_relaxed);
}

// Whether the calling thread is inside a parallel loop. The engine must not jump out of one: its helpers still use the
// loop's frame. Such a loop is stopped by the flag above and raises when it has ended.
extern "C" __attribute__((visibility("default"))) int pluss_in_parallel(void) {
  return (pluss::msharp::parallel_worker_flag() || pluss::msharp::loops_active().load(std::memory_order_relaxed) > 0) ? 1 : 0;
}

// Called by the engine, on the cell's thread, once a cell has been stopped: drops the request.
extern "C" __attribute__((visibility("default"))) void pluss_after_stop(void) {
  pluss::msharp::stop_requested_flag().store(false, std::memory_order_relaxed);
}

namespace pluss::codem {

Series index_on_device(const Series& index, std::int64_t dim_size) {
  const ScalarType st = index.scalar_type();
  if (st == ScalarType::Bool) {
    PLUSS_CHECK(index.dim() == 1 && index.size(0) == dim_size,
                "Series::extract: boolean advanced index must be 1D and match the indexed dimension size");
    return ops_internal::nonzero(index).reshape({-1}).contiguous();
  }
  PLUSS_CHECK(dtype_of(st).is_integral(), "Series::extract: advanced index Series must be bool or integer dtype");
  const Series wide = index.to(ScalarType::Int64).reshape({index.numel()}).contiguous();
  if (wide.numel() == 0) return wide;
  const Series size = pluss::codem::factory::full({}, static_cast<double>(dim_size), ScalarType::Int64).to(wide.platform());
  const Series zero = pluss::codem::factory::zeros({}, ScalarType::Int64).to(wide.platform());
  const Series out = ops_internal::where(ops_internal::lt(wide, zero), ops_internal::add(wide, size), wide).contiguous();
  const ::pluss::detail::ResultRead checking;  // the two ends of the index, to raise on one out of range
  PLUSS_CHECK(ops_internal::amin(out).item<std::int64_t>() >= 0 && ops_internal::amax(out).item<std::int64_t>() < dim_size,
              "Series::extract: advanced index out of range");
  return out;
}

}  // namespace pluss::codem
