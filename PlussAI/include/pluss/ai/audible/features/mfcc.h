#pragma once

// Mel-frequency cepstral coefficients.

#include <pluss/ai/audible/features/mel.h>

namespace pluss::ai::audible {

struct MfccOptions {
  std::int64_t n_mfcc = 40;
  bool log_mels = false;  // natural logarithm of the mel energies instead of decibels
  bool ortho = true;      // orthonormal cosine transform
};

// [..., samples] to [..., n_mfcc, frames].
::pluss::Series mfcc(const ::pluss::Series& waveform, std::int64_t sample_rate, const MfccOptions& options = {},
                     const SpectrogramOptions& spectrum = {}, const MelOptions& mel = {});

}  // namespace pluss::ai::audible
