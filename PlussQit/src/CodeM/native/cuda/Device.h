// What every CUDA kernel in CodeM is written with. Include only from .cu files.
//
// A kernel is a loop over independent indices, so there is one __global__ function, device::each(), and each operation
// is the body it runs. Strided::at() turns an index into element offsets, which covers broadcasting and views without
// a kernel of its own for either.
#pragma once

#include "CodeM/core/Errors.h"
#include "CodeM/core/ScalarType.h"
#include "CodeM/core/SeriesSlim.h"

#include <cuda_runtime_api.h>

#include <cmath>
#include <cstdint>
#include <initializer_list>
#include <span>
#include <type_traits>

namespace pluss::codem::native::cuda::device {

constexpr int kThreads = 256;                // threads per block
constexpr std::int64_t kMaxBlocks = 1 << 16; // larger loops take several indices per thread
constexpr int kMaxRank = 8;                  // after neighbouring dimensions are merged

#ifdef PLUSS_CUDA_EMULATION

template <class Body>
void each(std::int64_t n, Body body) {
  for (std::int64_t i = 0; i < n; ++i) body(i);
}

template <class T>
inline void add_atomic(T* at, T value) { *at = static_cast<T>(*at + value); }

// *at = combine(*at, value), safe when several threads meet there. For 4 and 8 byte types.
template <class T, class Combine>
inline void combine_atomic(T* at, T value, Combine combine) { *at = combine(*at, value); }

#else

template <class Body>
__global__ void each_kernel_(Body body, std::int64_t n) {
  const std::int64_t step = static_cast<std::int64_t>(gridDim.x) * blockDim.x;
  for (std::int64_t i = static_cast<std::int64_t>(blockIdx.x) * blockDim.x + threadIdx.x; i < n; i += step) body(i);
}

// Runs body(i) for i in [0, n) on the GPU. Returns without waiting: reading the result on the host synchronizes.
template <class Body>
void each(std::int64_t n, Body body) {
  if (n <= 0) return;
  const std::int64_t wanted = (n + kThreads - 1) / kThreads;
  const unsigned blocks = static_cast<unsigned>(wanted < kMaxBlocks ? wanted : kMaxBlocks);
  each_kernel_<<<blocks, kThreads>>>(body, n);
  const cudaError_t status = cudaGetLastError();
  PLUSS_CHECK(status == cudaSuccess, std::string("CUDA kernel launch failed: ") + cudaGetErrorString(status));
}

__device__ inline void add_atomic(float* at, float value) { atomicAdd(at, value); }
__device__ inline void add_atomic(std::int32_t* at, std::int32_t value) { atomicAdd(at, value); }
// Not every toolkit has a signed 64-bit atomicAdd; the unsigned one adds two's complement numbers just as well.
__device__ inline void add_atomic(std::int64_t* at, std::int64_t value) {
  atomicAdd(reinterpret_cast<unsigned long long*>(at), static_cast<unsigned long long>(value));
}

template <class T, class Combine>
__device__ inline void combine_atomic(T* at, T value, Combine combine) {
  static_assert(sizeof(T) == 4 || sizeof(T) == 8);
  using Word = std::conditional_t<sizeof(T) == 4, unsigned, unsigned long long>;
  union Bits { T value; Word word; };
  Word* word = reinterpret_cast<Word*>(at);
  Bits held, next;
  held.word = *word;
  for (;;) {
    next.value = combine(held.value, value);
    const Word found = atomicCAS(word, held.word, next.word);
    if (found == held.word) return;
    held.word = found;
  }
}

// nvcc builds for compute capability 5.2 unless told otherwise, and that has no double atomicAdd.
__device__ inline void add_atomic(double* at, double value) {
#if defined(__CUDA_ARCH__) && __CUDA_ARCH__ < 600
  combine_atomic(at, value, [](double held, double more) { return held + more; });
#else
  atomicAdd(at, value);
#endif
}

#endif

// The positions of K operands walked together, in elements from each operand's own first one.
template <int K>
struct Strided {
  int rank = 0;
  std::int64_t shape[kMaxRank] = {};
  std::int64_t step[K][kMaxRank] = {};

  __host__ __device__ void at(std::int64_t index, std::int64_t (&offset)[K]) const {
    for (int k = 0; k < K; ++k) offset[k] = 0;
    for (int d = rank - 1; d >= 0; --d) {
      const std::int64_t position = index % shape[d];
      index /= shape[d];
      for (int k = 0; k < K; ++k) offset[k] += position * step[k][d];
    }
  }
};

// The walk over `shape` of operands that broadcast to it. Neighbouring dimensions every operand steps through evenly
// become one.
template <int K>
Strided<K> walk(std::span<const std::int64_t> shape, const Series* const (&operands)[K]) {
  Strided<K> out;
  const int rank = static_cast<int>(shape.size());
  for (int d = 0; d < rank; ++d) {
    if (shape[d] == 1) continue;
    std::int64_t step[K];
    for (int k = 0; k < K; ++k) {
      const Series& operand = *operands[k];
      const int own = d - (rank - static_cast<int>(operand.dim()));
      step[k] = own < 0 || operand.sizes()[own] == 1 ? 0 : operand.strides()[own];
    }
    bool merges = out.rank > 0;
    for (int k = 0; k < K && merges; ++k) merges = out.step[k][out.rank - 1] == step[k] * shape[d];
    if (merges) {
      out.shape[out.rank - 1] *= shape[d];
    } else {
      PLUSS_CHECK(out.rank < kMaxRank, "CUDA kernel: too many dimensions");
      out.shape[out.rank++] = shape[d];
    }
    for (int k = 0; k < K; ++k) out.step[k][out.rank - 1] = step[k];
  }
  return out;
}

template <class T>
T* data(const Series& s) { return reinterpret_cast<T*>(s.device_data()); }

// A complex number, laid out as std::complex and torch lay one out. std::complex has no device code.
template <class T>
struct Cx {
  T re, im;
};

__host__ __device__ inline float magnitude(Cx<float> z) { return hypotf(z.re, z.im); }
__host__ __device__ inline double magnitude(Cx<double> z) { return hypot(z.re, z.im); }
__host__ __device__ inline float argument(Cx<float> z) { return atan2f(z.im, z.re); }
__host__ __device__ inline double argument(Cx<double> z) { return atan2(z.im, z.re); }

template <class T>
__host__ __device__ inline Cx<T> operator+(Cx<T> a, Cx<T> b) { return {a.re + b.re, a.im + b.im}; }
template <class T>
__host__ __device__ inline Cx<T> operator-(Cx<T> a, Cx<T> b) { return {a.re - b.re, a.im - b.im}; }
template <class T>
__host__ __device__ inline Cx<T> operator*(Cx<T> a, Cx<T> b) {
  return {a.re * b.re - a.im * b.im, a.re * b.im + a.im * b.re};
}
// Smith's method: dividing by the larger part of b first keeps b.re^2 + b.im^2 from overflowing.
template <class T>
__host__ __device__ inline Cx<T> operator/(Cx<T> a, Cx<T> b) {
  const T re = b.re < T(0) ? -b.re : b.re;
  const T im = b.im < T(0) ? -b.im : b.im;
  if (re >= im) {
    if (re == T(0) && im == T(0)) return {a.re / re, a.im / im};
    const T ratio = b.im / b.re;
    const T scale = T(1) / (b.re + b.im * ratio);
    return {(a.re + a.im * ratio) * scale, (a.im - a.re * ratio) * scale};
  }
  const T ratio = b.re / b.im;
  const T scale = T(1) / (b.re * ratio + b.im);
  return {(a.re * ratio + a.im) * scale, (a.im * ratio - a.re) * scale};
}

#ifndef PLUSS_CUDA_EMULATION
template <class T>
__device__ inline void add_atomic(Cx<T>* at, Cx<T> value) {
  add_atomic(&at->re, value.re);
  add_atomic(&at->im, value.im);
}
#endif

template <class T>
struct is_complex : std::false_type {};
template <class T>
struct is_complex<Cx<T>> : std::true_type {};

// Calls fn(Cx<T>{}) for a complex `dtype`.
template <class Fn>
bool with_complex(ScalarType dtype, Fn&& fn) {
  if (dtype == ScalarType::Complex64) return fn(Cx<float>{}), true;
  if (dtype == ScalarType::Complex128) return fn(Cx<double>{}), true;
  return false;
}

// For work that only moves elements: calls fn with an unsigned type, or a pair, as wide as an element of `dtype`.
struct Bytes16 {
  std::uint64_t low, high;
};
template <class Fn>
bool with_item(ScalarType dtype, Fn&& fn) {
  switch (dtype_of(dtype).itemsize) {
    case 1: fn(std::uint8_t{}); return true;
    case 2: fn(std::uint16_t{}); return true;
    case 4: fn(std::uint32_t{}); return true;
    case 8: fn(std::uint64_t{}); return true;
    case 16: fn(Bytes16{}); return true;
    default: return false;
  }
}

// Calls fn(T{}) with the C++ type of `dtype`. False for the types without device arithmetic (half, float8, complex).
template <class Fn>
bool with_type(ScalarType dtype, Fn&& fn) {
  switch (dtype) {
    case ScalarType::Bool: fn(bool{}); return true;
    case ScalarType::UInt8: fn(std::uint8_t{}); return true;
    case ScalarType::UInt16: fn(std::uint16_t{}); return true;
    case ScalarType::UInt32: fn(std::uint32_t{}); return true;
    case ScalarType::UInt64: fn(std::uint64_t{}); return true;
    case ScalarType::Int8: fn(std::int8_t{}); return true;
    case ScalarType::Int16: fn(std::int16_t{}); return true;
    case ScalarType::Int32: fn(std::int32_t{}); return true;
    case ScalarType::Int64: fn(std::int64_t{}); return true;
    case ScalarType::Float32: fn(float{}); return true;
    case ScalarType::Float64: fn(double{}); return true;
    default: return false;
  }
}

} // namespace pluss::codem::native::cuda::device
