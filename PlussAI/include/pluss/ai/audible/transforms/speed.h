#pragma once

// Playing faster or slower, which moves the pitch with it.

#include <pluss/core.h>

#include <cstdint>

namespace pluss::ai::audible {

// The waveform as it sounds at `factor` times the speed, still at `sample_rate`.
::pluss::Series speed(const ::pluss::Series& waveform, std::int64_t sample_rate, double factor);

}  // namespace pluss::ai::audible
