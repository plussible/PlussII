#pragma once

// Changing duration without changing pitch, by a phase vocoder.

#include <pluss/core.h>

#include <cstdint>

namespace pluss::ai::audible {

// A complex spectrum [..., frequencies, frames] made with `hop_length`, replayed `rate` times as fast. Turn it back
// with inverse_spectrogram().
::pluss::Series time_stretch(const ::pluss::Series& spectrum, double rate, std::int64_t hop_length);

}  // namespace pluss::ai::audible
