#pragma once

// Linear-frequency cepstral coefficients: MFCC's counterpart with evenly spaced filters.

#include <pluss/ai/audible/features/spectrogram.h>

namespace pluss::ai::audible {

struct LfccOptions {
  std::int64_t n_lfcc = 40;
  std::int64_t n_filters = 128;
  double f_min = 0.0;
  double f_max = 0.0;       // 0: half the sample rate
  bool log_linear = false;  // natural logarithm of the filter energies instead of decibels
  bool ortho = true;        // orthonormal cosine transform
};

// The filter bank, [n_freqs, n_filters].
::pluss::Series linear_filters(std::int64_t n_freqs, std::int64_t sample_rate, const LfccOptions& options = {},
                               const ::pluss::Config& config = {});

// [..., samples] to [..., n_lfcc, frames].
::pluss::Series lfcc(const ::pluss::Series& waveform, std::int64_t sample_rate, const LfccOptions& options = {},
                     const SpectrogramOptions& spectrum = {});

}  // namespace pluss::ai::audible
