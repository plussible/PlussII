#pragma once

#include <cstdint>
#include <cstring>
#include <type_traits>

// Internal contiguous spans. Keep all vector values inside the target-specific
// caller. Bytes == 0 is the portable implementation (compiler SIMD allowed).
namespace pluss::codem::native::cpu::simd {

#if defined(__GNUC__) || defined(__clang__)
#define PLUSS_SIMD_INLINE inline __attribute__((always_inline))
#else
#define PLUSS_SIMD_INLINE inline
#endif

template<class T, int Bytes>
struct Block {
  static_assert(std::is_same_v<T, float> || std::is_same_v<T, double>);
  static_assert(Bytes == 16 || Bytes == 32 || Bytes == 64);
#if defined(__GNUC__) || defined(__clang__)
  typedef T Value __attribute__((vector_size(Bytes)));
#else
  static_assert(Bytes == 0, "Only the portable specialization is available");
  using Value = T;
#endif
  static constexpr int lanes = Bytes / sizeof(T);

  // No alignment assumption beyond T, including for sliced Series.
  static PLUSS_SIMD_INLINE void load(Value& v, const T* src) {
    std::memcpy(&v, src, Bytes);
  }
  static PLUSS_SIMD_INLINE void store(T* dst, const Value& v) {
    std::memcpy(dst, &v, Bytes);
  }
};

template<class T>
struct Block<T, 0> {
  using Value = T;
  static constexpr int lanes = 1;
  static inline void load(T& v, const T* src) { v = *src; }
  static inline void store(T* dst, const T& v) { *dst = v; }
};

enum class Op { Add, Multiply, Subtract, Divide };

template<Op operation, class T>
PLUSS_SIMD_INLINE void apply(T& out, const T& x, const T& y) {
  if constexpr (operation == Op::Add) out = x + y;
  else if constexpr (operation == Op::Multiply) out = x * y;
  else if constexpr (operation == Op::Subtract) out = x - y;
  else out = x / y;
}

template<Op operation, class T, int Bytes>
PLUSS_SIMD_INLINE void binary(const T* a, const T* b, T* out, std::int64_t n) {
  using B = Block<T, Bytes>;
  std::int64_t i = 0;
  for (; i <= n - B::lanes; i += B::lanes) {
    typename B::Value x, y;
    B::load(x, a + i);
    B::load(y, b + i);
    typename B::Value z;
    apply<operation>(z, x, y);
    B::store(out + i, z);
  }
  for (; i < n; ++i) apply<operation>(out[i], a[i], b[i]);
}

// Native-precision lane accumulation. Reduction order depends on the width.
// This primitive does not replace the public Series widened sum.
template<class T, int Bytes>
PLUSS_SIMD_INLINE T sum(const T* a, std::int64_t n) {
  using B = Block<T, Bytes>;
  typename B::Value accum{};
  std::int64_t i = 0;
  for (; i <= n - B::lanes; i += B::lanes) {
    typename B::Value x;
    B::load(x, a + i);
    accum += x;
  }
  // Taking the address of accum for a final memcpy makes GCC spill it
  // on every FP32 iteration on AArch64. Read the lanes directly instead.
  T result = 0;
  if constexpr (Bytes == 0) result += accum;
  else for (int lane = 0; lane < B::lanes; ++lane) result += accum[lane];
  for (; i < n; ++i) result += a[i];
  return result;
}

#undef PLUSS_SIMD_INLINE
} // namespace pluss::codem::native::cpu::simd
