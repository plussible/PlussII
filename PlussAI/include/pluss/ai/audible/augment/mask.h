#pragma once

// SpecAugment: blanking a band of frequencies or a stretch of time in a spectrogram.

#include <pluss/core.h>

#include <cstdint>

namespace pluss::ai::audible {

// One band of random width (below `max_width`) at a random place is set to `value`. Draws follow pluss's seed; a seed
// of your own (not 0) fixes one call. With `each`, every spectrogram in a batch gets its own band.
struct MaskOptions {
  std::int64_t max_width = 0;
  double value = 0.0;
  bool each = false;
  std::uint64_t seed = 0;
};

// On [..., frequencies, frames].
::pluss::Series mask_frequency(const ::pluss::Series& spectrogram, const MaskOptions& options);
::pluss::Series mask_time(const ::pluss::Series& spectrogram, const MaskOptions& options);

}  // namespace pluss::ai::audible
