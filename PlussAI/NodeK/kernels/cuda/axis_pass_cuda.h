#pragma once

// What the CUDA kernels are given and give back. Plain arrays and standard headers only: NVIDIA's compiler builds the
// kernel file and does not take the library's headers, so Series, taps and errors stay on the C++ side.

#include <cstddef>
#include <cstdint>

namespace pluss::ai::detail::plane {

struct Axis {
  std::int64_t outer = 0;
  std::int64_t in = 0;
  std::int64_t inner = 0;
};

namespace cuda {

// The taps of a pass, held on the host: `count` has `out` entries, `index` and `weight` have `out * width`.
struct HostTaps {
  std::int64_t out = 0;
  std::int64_t width = 0;
  const std::int32_t* count = nullptr;
  const std::int32_t* index = nullptr;
  const void* weight = nullptr;  // float, double or int16, matching the pass
};

// `source` and `target` are device memory. Each returns nullptr, or what CUDA reported.
const char* weigh(const float* source, float* target, Axis axis, HostTaps taps);
const char* weigh(const double* source, double* target, Axis axis, HostTaps taps);
const char* weigh(const std::uint8_t* source, std::uint8_t* target, Axis axis, HostTaps taps, int precision);
const char* copy(const void* source, void* target, Axis axis, HostTaps taps, std::size_t item, const void* fill);

const char* max(const float* source, float* target, std::int32_t* arg, Axis axis, HostTaps taps);
const char* max(const double* source, double* target, std::int32_t* arg, Axis axis, HostTaps taps);
const char* collect(const float* source, const std::int32_t* arg, float* target, Axis axis, HostTaps back);
const char* collect(const double* source, const std::int32_t* arg, double* target, Axis axis, HostTaps back);

}  // namespace cuda
}  // namespace pluss::ai::detail::plane
