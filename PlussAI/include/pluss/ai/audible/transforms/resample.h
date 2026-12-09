#pragma once

// Changing the sample rate.

#include <pluss/core.h>

#include <cstdint>

namespace pluss::ai::audible {

struct ResampleOptions {
  std::int64_t filter_width = 6;  // zero crossings of the sinc on each side; more is sharper and slower
  double rolloff = 0.99;          // cut-off, as a fraction of the lower of the two Nyquist frequencies
};

// [..., samples] at `from` samples a second to the same sound at `to`, by band-limited (Hann-windowed sinc)
// interpolation.
::pluss::Series resample(const ::pluss::Series& waveform, std::int64_t from, std::int64_t to,
                         const ResampleOptions& options = {});

}  // namespace pluss::ai::audible
