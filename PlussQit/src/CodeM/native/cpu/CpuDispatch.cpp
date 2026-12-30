#include "CodeM/native/cpu/CpuDispatch.h"

#include <cstdlib>
#include <cstring>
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

template<class T, bool Multiply>
void baseline(const T* a, const T* b, T* out, std::int64_t n) {
  for (std::int64_t i = 0; i < n; ++i)
    out[i] = Multiply ? a[i] * b[i] : a[i] + b[i];
}

#if defined(PLUSS_DISPATCH_NEON) || defined(PLUSS_DISPATCH_X86)
// Full blocks only. memcpy allows unaligned views without violating aliasing.
// The target attributes apply to individual entry points, never to the probe.
template<class T, bool Multiply, int Bytes>
__attribute__((always_inline)) inline void blocks(const T* a, const T* b, T* out, std::int64_t n) {
  typedef T Vec __attribute__((vector_size(Bytes)));
  constexpr std::int64_t width = Bytes / sizeof(T);
  std::int64_t i = 0;
  for (; i <= n - width; i += width) {
    Vec x, y;
    std::memcpy(&x, a+i, Bytes);
    std::memcpy(&y, b+i, Bytes);
    Vec z = Multiply ? x*y : x+y;
    std::memcpy(out+i, &z, Bytes);
  }
  for (; i < n; ++i) out[i] = Multiply ? a[i] * b[i] : a[i] + b[i];
}
#endif

#ifdef PLUSS_DISPATCH_X86
template<class T, bool Multiply>
__attribute__((target("avx2"), noinline))
void avx2(const T* a, const T* b, T* out, std::int64_t n) {
  blocks<T, Multiply, 32>(a, b, out, n);
}
template<class T, bool Multiply>
__attribute__((target("avx512f"), noinline))
void avx512(const T* a, const T* b, T* out, std::int64_t n) {
  blocks<T, Multiply, 64>(a, b, out, n);
}
#endif

#ifdef PLUSS_DISPATCH_APPLE
template<class T, bool Multiply>
void apple(const T* a, const T* b, T* out, std::int64_t n) {
  if (n == 0) return;
  if constexpr (std::is_same_v<T, float>) {
    if constexpr (Multiply) vDSP_vmul(a, 1, b, 1, out, 1, n);
    else vDSP_vadd(a, 1, b, 1, out, 1, n);
  } else {
    if constexpr (Multiply) vDSP_vmulD(a, 1, b, 1, out, 1, n);
    else vDSP_vaddD(a, 1, b, 1, out, 1, n);
  }
}
#endif

template<class T>
BinaryOps<T> bind_ops(Route route) noexcept {
  switch (route) {
#ifdef PLUSS_DISPATCH_APPLE
    case Route::Accelerate: return {apple<T,false>, apple<T,true>};
#endif
#ifdef PLUSS_DISPATCH_X86
    case Route::Avx512: return {avx512<T,false>, avx512<T,true>};
    case Route::Avx2: return {avx2<T,false>, avx2<T,true>};
#endif
#ifdef PLUSS_DISPATCH_NEON
    case Route::Neon: return {blocks<T,false,16>, blocks<T,true,16>};
#endif
    default: return {baseline<T,false>, baseline<T,true>};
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
    return Arithmetic{choice, bind_ops<float>(choice.route), bind_ops<double>(choice.route)};
  }();
  return table;
}
} // namespace pluss::codem::native::cpu::dispatch
