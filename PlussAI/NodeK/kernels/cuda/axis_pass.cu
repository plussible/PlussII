// The CUDA passes: one thread per output element, reading the same taps as the CPU. The taps are copied to the device for
// the length of the call.

#include "axis_pass_cuda.h"

#include "CodeM/native/cuda/Device.h"

#include <cmath>
#include <cstring>
#include <type_traits>

namespace pluss::ai::detail::plane::cuda {
namespace {

// A host array on the device, freed when it goes out of scope. `status` keeps the first thing that went wrong.
class Uploaded {
 public:
  Uploaded(const void* values, std::size_t bytes, cudaError_t& status) {
    if (status == cudaSuccess) status = cudaMalloc(&data_, bytes ? bytes : 1);
    if (status == cudaSuccess && bytes) status = cudaMemcpy(data_, values, bytes, cudaMemcpyHostToDevice);
  }
  ~Uploaded() { cudaFree(data_); }
  Uploaded(const Uploaded&) = delete;
  Uploaded& operator=(const Uploaded&) = delete;
  template <class T>
  const T* as() const { return static_cast<const T*>(data_); }

 private:
  void* data_ = nullptr;
};

template <class T, class W, class Sum>
void weigh_kernel(const T* x, T* y, const std::int32_t* count, const std::int32_t* index, const W* weight,
                             std::int64_t in, std::int64_t out, std::int64_t inner, std::int64_t width, int precision,
                             std::int64_t total) {
  ::pluss::codem::native::cuda::device::each(total, [=] __device__ (std::int64_t at) {
  const std::int64_t k = at % inner;
  const std::int64_t i = (at / inner) % out;
  const std::int64_t o = at / (inner * out);
  Sum sum = (!std::is_same<T, Sum>::value && precision > 0) ? static_cast<Sum>(1 << (precision - 1)) : Sum(0);
  for (std::int32_t j = 0; j < count[i]; ++j) {
    const std::int64_t tap = i * width + j;
    sum += static_cast<Sum>(x[(o * in + index[tap]) * inner + k]) * static_cast<Sum>(weight[tap]);
  }
  T* const result = y + at;  // nvcc: a device lambda may not first capture a variable inside `if constexpr`
  if constexpr (std::is_same_v<T, Sum>) {
    *result = sum;
  } else {
    const Sum shifted = sum >> precision;
    *result = static_cast<T>(shifted < 0 ? 0 : (shifted > 255 ? 255 : shifted));
  }
  });
}

template <class T>
void copy_kernel(const T* x, T* y, const std::int32_t* count, const std::int32_t* index, T fill,
                            std::int64_t in, std::int64_t out, std::int64_t inner, std::int64_t width,
                            std::int64_t total) {
  ::pluss::codem::native::cuda::device::each(total, [=] __device__ (std::int64_t at) {
  const std::int64_t k = at % inner;
  const std::int64_t i = (at / inner) % out;
  const std::int64_t o = at / (inner * out);
  y[at] = count[i] ? x[(o * in + index[i * width]) * inner + k] : fill;
  });
}

template <class T>
void max_kernel(const T* x, T* y, std::int32_t* arg, const std::int32_t* count, const std::int32_t* index,
                           std::int64_t in, std::int64_t out, std::int64_t inner, std::int64_t width, T lowest,
                           std::int64_t total) {
  ::pluss::codem::native::cuda::device::each(total, [=] __device__ (std::int64_t at) {
  const std::int64_t k = at % inner;
  const std::int64_t i = (at / inner) % out;
  const std::int64_t o = at / (inner * out);
  T best = lowest;
  std::int32_t chosen = -1;
  for (std::int32_t j = 0; j < count[i]; ++j) {
    const std::int32_t from = index[i * width + j];
    const T value = x[(o * in + from) * inner + k];
    if (j == 0 || value > best || value != value) {
      best = value;
      chosen = from;
    }
  }
  y[at] = best;
  arg[at] = chosen;
  });
}

template <class T>
void collect_kernel(const T* x, const std::int32_t* arg, T* y, const std::int32_t* count,
                               const std::int32_t* index, std::int64_t in, std::int64_t out, std::int64_t inner,
                               std::int64_t width, std::int64_t total) {
  ::pluss::codem::native::cuda::device::each(total, [=] __device__ (std::int64_t at) {
  const std::int64_t k = at % inner;
  const std::int64_t j = (at / inner) % out;
  const std::int64_t o = at / (inner * out);
  T sum = T(0);
  for (std::int32_t n = 0; n < count[j]; ++n) {
    const std::int64_t from = (o * in + index[j * width + n]) * inner + k;
    if (arg[from] == j) sum += x[from];
  }
  y[at] = sum;
  });
}

// After a launch: nullptr, or why the kernel did not run.
const char* finish() {
  cudaError_t status = cudaGetLastError();
  if (status == cudaSuccess) status = cudaDeviceSynchronize();
  return status == cudaSuccess ? nullptr : cudaGetErrorString(status);
}

template <class T, class W, class Sum>
const char* weigh_pass(const T* source, T* target, Axis axis, HostTaps taps, int precision) {
  cudaError_t status = cudaSuccess;
  const std::size_t slots = static_cast<std::size_t>(taps.out * taps.width);
  const Uploaded count(taps.count, taps.out * sizeof(std::int32_t), status);
  const Uploaded index(taps.index, slots * sizeof(std::int32_t), status);
  const Uploaded weight(taps.weight, slots * sizeof(W), status);
  if (status != cudaSuccess) return cudaGetErrorString(status);
  const std::int64_t total = axis.outer * taps.out * axis.inner;
  weigh_kernel<T, W, Sum>(
      source, target, count.template as<std::int32_t>(), index.template as<std::int32_t>(), weight.template as<W>(),
      axis.in, taps.out, axis.inner, taps.width, precision, total);
  return finish();
}

template <class T>
const char* max_pass(const T* source, T* target, std::int32_t* arg, Axis axis, HostTaps taps) {
  cudaError_t status = cudaSuccess;
  const Uploaded count(taps.count, taps.out * sizeof(std::int32_t), status);
  const Uploaded index(taps.index, taps.out * taps.width * sizeof(std::int32_t), status);
  if (status != cudaSuccess) return cudaGetErrorString(status);
  const std::int64_t total = axis.outer * taps.out * axis.inner;
  max_kernel<T>(source, target, arg, count.as<std::int32_t>(),
                                                    index.as<std::int32_t>(), axis.in, taps.out, axis.inner,
                                                    taps.width, static_cast<T>(-INFINITY), total);
  return finish();
}

template <class T>
const char* collect_pass(const T* source, const std::int32_t* arg, T* target, Axis axis, HostTaps back) {
  cudaError_t status = cudaSuccess;
  const Uploaded count(back.count, back.out * sizeof(std::int32_t), status);
  const Uploaded index(back.index, back.out * back.width * sizeof(std::int32_t), status);
  if (status != cudaSuccess) return cudaGetErrorString(status);
  const std::int64_t total = axis.outer * back.out * axis.inner;
  collect_kernel<T>(source, arg, target, count.as<std::int32_t>(),
                                                        index.as<std::int32_t>(), axis.in, back.out, axis.inner,
                                                        back.width, total);
  return finish();
}

}  // namespace

const char* weigh(const float* source, float* target, Axis axis, HostTaps taps) {
  return weigh_pass<float, float, float>(source, target, axis, taps, 0);
}
const char* weigh(const double* source, double* target, Axis axis, HostTaps taps) {
  return weigh_pass<double, double, double>(source, target, axis, taps, 0);
}
const char* weigh(const std::uint8_t* source, std::uint8_t* target, Axis axis, HostTaps taps, int precision) {
  return weigh_pass<std::uint8_t, std::int16_t, std::int32_t>(source, target, axis, taps, precision);
}

const char* copy(const void* source, void* target, Axis axis, HostTaps taps, std::size_t item, const void* fill) {
  cudaError_t status = cudaSuccess;
  const Uploaded count(taps.count, taps.out * sizeof(std::int32_t), status);
  const Uploaded index(taps.index, taps.out * taps.width * sizeof(std::int32_t), status);
  if (status != cudaSuccess) return cudaGetErrorString(status);
  const std::int64_t total = axis.outer * taps.out * axis.inner;
  const auto launch = [&](auto tag) {
    using T = decltype(tag);
    T held{};
    std::memcpy(&held, fill, sizeof(T));
    copy_kernel<T>(
        static_cast<const T*>(source), static_cast<T*>(target), count.as<std::int32_t>(), index.as<std::int32_t>(),
        held, axis.in, taps.out, axis.inner, taps.width, total);
  };
  switch (item) {
    case 1: launch(std::uint8_t{}); break;
    case 2: launch(std::uint16_t{}); break;
    case 4: launch(std::uint32_t{}); break;
    case 8: launch(std::uint64_t{}); break;
    default: launch(uint4{}); break;
  }
  return finish();
}

const char* max(const float* source, float* target, std::int32_t* arg, Axis axis, HostTaps taps) {
  return max_pass(source, target, arg, axis, taps);
}
const char* max(const double* source, double* target, std::int32_t* arg, Axis axis, HostTaps taps) {
  return max_pass(source, target, arg, axis, taps);
}
const char* collect(const float* source, const std::int32_t* arg, float* target, Axis axis, HostTaps back) {
  return collect_pass(source, arg, target, axis, back);
}
const char* collect(const double* source, const std::int32_t* arg, double* target, Axis axis, HostTaps back) {
  return collect_pass(source, arg, target, axis, back);
}

}  // namespace pluss::ai::detail::plane::cuda
