#pragma once

// How a signal is cut into frames: what the forward and inverse transforms must agree on.

#include "waveform.h"

#include "pluss/ai/audible/features/spectrogram.h"

#include <numbers>

namespace pluss::ai::audible::detail {

struct Framing {
  std::int64_t win_length;
  std::int64_t hop;
  Series window;  // placed and typed like the data
};

[[nodiscard]] inline Framing framing_of(const SpectrogramOptions& o, ScalarType type, Platform platform,
                                        const char* who) {
  const std::int64_t win_length = o.win_length > 0 ? o.win_length : o.n_fft;
  const std::int64_t hop = o.hop_length > 0 ? o.hop_length : win_length / 2;
  PLUSS_CHECK(o.n_fft > 0 && win_length <= o.n_fft && hop > 0 && o.pad >= 0,
              std::string(who) + ": needs 0 < win_length <= n_fft, hop_length > 0 and pad >= 0.");
  // periodic windows: their next sample would repeat the first
  const Series cosine = (ramp(win_length) * (2.0 * std::numbers::pi / static_cast<double>(win_length))).cos();
  const Series window = o.window == Window::Hann ? cosine * -0.5 + 0.5 : cosine * -0.46 + 0.54;
  return {win_length, hop, placed(window, type, platform)};
}

// The sizes of everything but the last `kept` dimensions, followed by `tail`.
[[nodiscard]] inline std::vector<std::int64_t> shaped_like(const Series& x, std::int64_t kept,
                                                           std::initializer_list<std::int64_t> tail) {
  std::vector<std::int64_t> shape(x.sizes().begin(), x.sizes().end() - kept);
  shape.insert(shape.end(), tail);
  return shape;
}

}  // namespace pluss::ai::audible::detail
