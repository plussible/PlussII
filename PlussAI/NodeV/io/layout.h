#pragma once

// Codecs work on interleaved rows (height, width, channels); images are planar (channels, height, width).

#include <cstddef>
#include <cstdint>

namespace pluss::ai::insight::detail {

// One interleaved row into row `row` of the planes.
template <class T>
void split_row(const T* line, T* planes, std::int64_t row, std::int64_t channels, std::int64_t height,
               std::int64_t width) {
  for (std::int64_t c = 0; c < channels; ++c) {
    T* to = planes + (c * height + row) * width;
    for (std::int64_t x = 0; x < width; ++x) to[x] = line[x * channels + c];
  }
}

// Row `row` of the planes into one interleaved row.
template <class T>
void merge_row(const T* planes, T* line, std::int64_t row, std::int64_t channels, std::int64_t height,
               std::int64_t width) {
  for (std::int64_t c = 0; c < channels; ++c) {
    const T* from = planes + (c * height + row) * width;
    for (std::int64_t x = 0; x < width; ++x) line[x * channels + c] = from[x];
  }
}

}  // namespace pluss::ai::insight::detail
