#pragma once

// A waveform from magnitudes alone, by Griffin-Lim phase reconstruction.

#include <pluss/ai/audible/features/spectrogram.h>

#include <cstdint>

namespace pluss::ai::audible {

struct GriffinLimOptions {
  std::int64_t iterations = 32;
  double momentum = 0.99;      // in [0, 1): the fast variant; 0 is the original method
  bool random_start = true;    // start from random phases, otherwise from zero phase
  std::uint64_t seed = 0;      // of the random phases; 0 follows pluss's seed
  std::int64_t length = -1;    // samples to return; -1 takes what the frames cover
};

// [..., n_fft / 2 + 1, frames] to [..., samples]. `options` are those the spectrogram was made with: its `power` says
// what the values are. It must have been made without padding or normalisation, with centred frames.
::pluss::Series griffin_lim(const ::pluss::Series& spectrogram, const SpectrogramOptions& options = {},
                            const GriffinLimOptions& search = {});

}  // namespace pluss::ai::audible
