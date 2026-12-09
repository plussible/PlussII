#pragma once

// Short-time spectra.

#include <pluss/core.h>

#include <cstdint>
#include <optional>

namespace pluss::ai::audible {

enum class Window { Hann, Hamming };

// How a spectrogram is scaled: not at all, by the window's energy, or by the frame length.
enum class Normalize { None, Window, Frame };

// How frames at the two ends are completed when `center` is on.
enum class EdgeMode { Reflect, Zero };

struct SpectrogramOptions {
  std::int64_t n_fft = 400;
  std::int64_t win_length = 0;  // 0: n_fft
  std::int64_t hop_length = 0;  // 0: half the window
  std::int64_t pad = 0;         // zeros added to both ends of the waveform first
  Window window = Window::Hann;
  std::optional<double> power = 2.0;  // 2 energy, 1 magnitude, none for the complex values
  Normalize normalize = Normalize::None;
  bool center = true;  // frame i is centred on sample i * hop_length
  EdgeMode edges = EdgeMode::Reflect;
};

// [..., samples] to [..., n_fft / 2 + 1, frames].
::pluss::Series spectrogram(const ::pluss::Series& waveform, const SpectrogramOptions& options = {});

}  // namespace pluss::ai::audible
