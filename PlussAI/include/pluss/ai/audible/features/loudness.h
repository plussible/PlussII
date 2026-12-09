#pragma once

// Perceived loudness as broadcasters measure it (ITU-R BS.1770).

#include <pluss/core.h>

#include <cstdint>

namespace pluss::ai::audible {

// [..., channels, samples] to [...] in LKFS, for up to 5 channels in the order left, right, centre, left surround,
// right surround. The signal must be at least 0.4 seconds long.
::pluss::Series loudness(const ::pluss::Series& waveform, std::int64_t sample_rate);

}  // namespace pluss::ai::audible
