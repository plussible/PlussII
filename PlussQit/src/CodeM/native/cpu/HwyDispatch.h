#pragma once
// Glue between the Series kernels and the vector kernels in HwyKernels.h, for contiguous float32 and float64 data.
// Everything here is empty where PLUSS_HAS_HWY is not 1 (macOS, where the system library does this work), so a call site needs
// only a guarded line and falls through to the existing loop when the data is not contiguous or the type has no vector kernel.
#if defined(PLUSS_HAS_HWY) && PLUSS_HAS_HWY

#include "CodeM/core/SeriesSlim.h"
#include "CodeM/native/cpu/HwyKernels.h"
#include "MSharp/Parallel.h"

#include <algorithm>
#include <cstddef>
#include <cstdint>

namespace pluss::codem::native::cpu::hwy_dispatch {

// Elements per call below which one thread does the work. Add, negate, relu and the like are limited by memory speed, so more
// threads help only on large arrays; the maths functions do enough work per element to be split sooner.
constexpr std::int64_t kMemoryBound = 1LL << 20;
constexpr std::int64_t kComputeBound = 1LL << 17;

template <class Fn>
inline void chunks(std::int64_t n, std::int64_t threshold, Fn&& fn) {
  if (n < threshold) {
    fn(std::int64_t{0}, n);
    return;
  }
  const std::int64_t grain = std::max<std::int64_t>(threshold / 4, n / 32);
  pluss::msharp::parallel_for(0, n, grain, [&](std::int64_t b0, std::int64_t b1) { fn(b0, b1); });
}

inline bool same_shape(const Series& a, const Series& b) {
  return a.sizes().size() == b.sizes().size() && std::equal(a.sizes().begin(), a.sizes().end(), b.sizes().begin());
}

// out[i] = kernel(a[i]) over the whole of a contiguous Series. False when the data is not in that shape.
template <class T, class Kernel>
inline bool unary(const Series& a, Series& out, Kernel kernel, std::int64_t threshold) {
  if (!(a.is_contiguous() && out.is_contiguous() && a.numel() == out.numel() && same_shape(a, out))) return false;
  const std::int64_t n = out.numel();
  if (n <= 0) return true;
  const auto* ap = reinterpret_cast<const T*>(a.raw_data());
  auto* op = reinterpret_cast<T*>(out.raw_data());
  chunks(n, threshold, [&](std::int64_t b0, std::int64_t b1) { kernel(ap + b0, op + b0, static_cast<std::size_t>(b1 - b0)); });
  return true;
}

// out[i] = kernel(a[i], b[i]) over contiguous Series of one shape.
template <class T, class Kernel>
inline bool binary(const Series& a, const Series& b, Series& out, Kernel kernel, std::int64_t threshold) {
  if (!(a.is_contiguous() && b.is_contiguous() && out.is_contiguous() && a.numel() == b.numel() && a.numel() == out.numel() &&
        same_shape(a, b) && same_shape(a, out)))
    return false;
  const std::int64_t n = out.numel();
  if (n <= 0) return true;
  const auto* ap = reinterpret_cast<const T*>(a.raw_data());
  const auto* bp = reinterpret_cast<const T*>(b.raw_data());
  auto* op = reinterpret_cast<T*>(out.raw_data());
  chunks(n, threshold, [&](std::int64_t b0, std::int64_t b1) { kernel(ap + b0, bp + b0, op + b0, static_cast<std::size_t>(b1 - b0)); });
  return true;
}

}  // namespace pluss::codem::native::cpu::hwy_dispatch

// A call site is one of these lines, placed before the existing loop of that type. KERNEL names a function in hwy_kernels.
#define PLUSS_HWY_UNARY(T, KERNEL, THRESHOLD)                                                                                    \
  if (::pluss::codem::native::cpu::hwy_dispatch::unary<T>(                                                                       \
          a, out, [](const T* x, T* o, std::size_t n) { ::pluss::codem::native::cpu::hwy_kernels::KERNEL(x, o, n); },           \
          ::pluss::codem::native::cpu::hwy_dispatch::THRESHOLD))                                                                 \
    return;
#define PLUSS_HWY_BINARY(T, KERNEL)                                                                                              \
  if (::pluss::codem::native::cpu::hwy_dispatch::binary<T>(                                                                      \
          a, b, out,                                                                                                             \
          [](const T* x, const T* y, T* o, std::size_t n) { ::pluss::codem::native::cpu::hwy_kernels::KERNEL(x, y, o, n); },     \
          ::pluss::codem::native::cpu::hwy_dispatch::kMemoryBound))                                                              \
    return;

#else  // no vector kernels on this system

#define PLUSS_HWY_UNARY(T, KERNEL, THRESHOLD)
#define PLUSS_HWY_BINARY(T, KERNEL)

#endif
