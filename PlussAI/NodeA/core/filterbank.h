#pragma once

// Adopted from torchaudio, which adopted it from Librosa.
// Triangular filters along a frequency axis, whatever spaces their corners.

#include "waveform.h"

namespace pluss::ai::audible::detail {

// [n_freqs, filters] from filters + 2 corner frequencies: filter i rises from corner i to i + 1 and falls to i + 2.
[[nodiscard]] inline Series triangles(const Series& corners, std::int64_t n_freqs, double nyquist) {
  const std::int64_t filters = corners.size(0) - 2;
  const Series frequencies = pluss::series::linspace(0.0, nyquist, n_freqs, ScalarType::Float64);
  const Series widths = corners.slice(0, 1, filters + 2) - corners.slice(0, 0, filters + 1);
  const Series slopes = corners.reshape({1, filters + 2}) - frequencies.reshape({n_freqs, 1});
  const Series down = slopes.slice(1, 0, filters).neg() / widths.slice(0, 0, filters);
  const Series up = slopes.slice(1, 2, filters + 2) / widths.slice(0, 1, filters + 1);
  return pluss::series::where(down.lt(up), down, up).clamp_min(0.0);
}

}  // namespace pluss::ai::audible::detail
