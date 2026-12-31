#include "CodeM/native/cpu/CpuDispatch.h"
#include "CodeM/native/cpu/Simd.h"
#include <cstdlib>

#include <type_traits>

#if defined(__x86_64__) || defined(_M_X64)
  #if defined(_MSC_VER)
    #include <intrin.h>
  #else
    #include <cpuid.h>
  #endif
  #if defined(__clang__) || defined(__GNUC__)
    #define PLUSS_DISPATCH_X86
  #endif
#elif defined(__aarch64__) || defined(_M_ARM64)
  #if defined(__linux__)
    #include <sys/auxv.h>
    #include <asm/hwcap.h>
  #elif defined(_WIN32)
    #define WIN32_LEAN_AND_MEAN
    #include <windows.h>
  #endif
  #if defined(__ARM_NEON) && (defined(__clang__) || defined(__GNUC__))
    #define PLUSS_DISPATCH_NEON
  #endif
#endif

#if defined(__APPLE__) && defined(PLUSS_HAS_ACCELERATE) && PLUSS_HAS_ACCELERATE
  #define PLUSS_DISPATCH_APPLE
  #include <Accelerate/Accelerate.h>
#endif

namespace pluss::codem::native::cpu::dispatch {
namespace {
Features probe() noexcept {
#if defined(__x86_64__) || defined(_M_X64)
  unsigned ecx, ebx7;
  std::uint64_t state;
  #if defined(_MSC_VER)
    int regs[4];
    __cpuid(regs, 0);
    if (regs[0] < 7) return {};
    __cpuidex(regs, 1, 0);
    ecx = static_cast<unsigned>(regs[2]);
    if (!can_read_xcr0(ecx)) return {};
    state = _xgetbv(0);
    __cpuidex(regs, 7, 0);
    ebx7 = static_cast<unsigned>(regs[1]);
  #else
    unsigned a, b, c, d;
    if (__get_cpuid_max(0, nullptr) < 7) return {};
    __cpuid_count(1, 0, a, b, ecx, d);
    if (!can_read_xcr0(ecx)) return {};
    unsigned lo, hi;
    __asm__ volatile("xgetbv" : "=a"(lo), "=d"(hi) : "c"(0));
    state = (std::uint64_t(hi) << 32) | lo;
    __cpuid_count(7, 0, a, ebx7, c, d);
  #endif
  return decode_x86(ecx, ebx7, state);
#elif defined(__aarch64__) || defined(_M_ARM64)
  #if defined(__linux__) && defined(HWCAP_ASIMD)
    return {(getauxval(AT_HWCAP) & HWCAP_ASIMD) != 0};
  #elif defined(_WIN32) && defined(PF_ARM_NEON_INSTRUCTIONS_AVAILABLE)
    return {IsProcessorFeaturePresent(PF_ARM_NEON_INSTRUCTIONS_AVAILABLE) != 0};
  #elif defined(__APPLE__)
    return {true}; // Advanced SIMD is part of the arm64 Apple ABI.
  #else
    return {};
  #endif
#else
  return {};
#endif
}

using simd::Op;
#ifdef PLUSS_DISPATCH_X86
// Compile each variant in isolation. The process entry point stays baseline-safe.
template<class T, Op operation>
__attribute__((target("avx2"), noinline))
void avx2(const T* a, const T* b, T* out, std::int64_t n) {
  simd::binary<operation, T, 32>(a, b, out, n);
}

template<class T>
__attribute__((target("avx2"), noinline))
T avx2_sum(const T* a, std::int64_t n) {
  return simd::sum<T, 32>(a, n);
}

template<class T, Op operation>
__attribute__((target("avx512f"), noinline))
void avx512(const T* a, const T* b, T* out, std::int64_t n) {
  simd::binary<operation, T, 64>(a, b, out, n);
}

template<class T>
__attribute__((target("avx512f"), noinline))
T avx512_sum(const T* a, std::int64_t n) {
  return simd::sum<T, 64>(a, n);
}
#endif

#ifdef PLUSS_DISPATCH_APPLE
template<class T>
T apple_sum(const T* a, std::int64_t n) {
  T result = 0;
  if (n > 0) {
    if constexpr (std::is_same_v<T, float>) vDSP_sve(a, 1, &result, n);
    else vDSP_sveD(a, 1, &result, n);
  }
  return result;
}

template<class T, Op operation>
void apple(const T* a, const T* b, T* out, std::int64_t n) {
  if (n == 0) return;
  if constexpr (std::is_same_v<T, float>) {
    if constexpr (operation == Op::Multiply) vDSP_vmul(a, 1, b, 1, out, 1, n);
    else vDSP_vadd(a, 1, b, 1, out, 1, n);
  } else {
    if constexpr (operation == Op::Multiply) vDSP_vmulD(a, 1, b, 1, out, 1, n);
    else vDSP_vaddD(a, 1, b, 1, out, 1, n);
  }
}
#endif

template<class T>
SpanOps<T> bind_ops(Route route) noexcept {
  switch (route) {
#ifdef PLUSS_DISPATCH_APPLE
    case Route::Accelerate: return {apple<T, Op::Add>, apple<T, Op::Multiply>, apple_sum<T>, simd::binary<Op::Subtract, T, 16>, simd::binary<Op::Divide, T, 16>};
#endif
#ifdef PLUSS_DISPATCH_X86
    case Route::Avx512: return {avx512<T, Op::Add>, avx512<T, Op::Multiply>, avx512_sum<T>, avx512<T, Op::Subtract>, avx512<T, Op::Divide>};
    case Route::Avx2: return {avx2<T, Op::Add>, avx2<T, Op::Multiply>, avx2_sum<T>, avx2<T, Op::Subtract>, avx2<T, Op::Divide>};
#endif
#ifdef PLUSS_DISPATCH_NEON
    case Route::Neon: return {simd::binary<Op::Add, T, 16>, simd::binary<Op::Multiply, T, 16>, simd::sum<T, 16>, simd::binary<Op::Subtract, T, 16>, simd::binary<Op::Divide, T, 16>};
#endif
    default: return {simd::binary<Op::Add, T, 0>, simd::binary<Op::Multiply, T, 0>, simd::sum<T, 0>, simd::binary<Op::Subtract, T, 0>, simd::binary<Op::Divide, T, 0>};
  }
}
} // namespace

const Features& capabilities() noexcept {
  static const Features cpu = probe();
  return cpu;
}

const char* name(Route route) noexcept {
  switch (route) {
    case Route::Accelerate: return "accelerate";
    case Route::Avx512: return "avx512";
    case Route::Avx2: return "avx2";
    case Route::Neon: return "neon";
    default: return "baseline";
  }
}

Variants arithmetic_variants() noexcept {
  Variants v;
#ifdef PLUSS_DISPATCH_APPLE
  v.accelerate = true;
#endif
#ifdef PLUSS_DISPATCH_X86
  v.built.avx2 = v.built.avx512f = true;
#endif
#ifdef PLUSS_DISPATCH_NEON
  v.built.neon = true;
#endif
  return v;
}

Selection select(Features cpu, Variants v, std::string_view request) noexcept {
  const bool automatic = request.empty() || request == "auto";
  if (v.accelerate && (automatic || request == "accelerate")) return {Route::Accelerate, false};
  if (cpu.avx512f && v.built.avx512f && (automatic || request == "avx512")) return {Route::Avx512, false};
  if (cpu.avx2 && v.built.avx2 && (automatic || request == "avx2")) return {Route::Avx2, false};
  if (cpu.neon && v.built.neon && (automatic || request == "neon")) return {Route::Neon, false};
  return {Route::Baseline, !automatic && request != "baseline"};
}

const Arithmetic& arithmetic() noexcept {
  static const Arithmetic table = [] {
    const char* env = std::getenv("PLUSS_CPU_DISPATCH");
    const auto choice = select(capabilities(), arithmetic_variants(), env ? env : "");
    // Cache a stable label alongside the route. getenv storage may change.
    std::string_view requested = "auto";
    if (env && *env) {
      requested = "unknown";
      for (const char* label : {"auto", "baseline", "avx2", "avx512", "neon", "accelerate"})
        if (std::string_view(env) == label) requested = label;
    }
    return Arithmetic{choice, bind_ops<float>(choice.route), bind_ops<double>(choice.route), requested};
  }();
  return table;
}
} // namespace pluss::codem::native::cpu::dispatch
