#pragma once

// Convolution along time, for reverberation and measured responses.

#include <pluss/core.h>

#include <cstdint>

namespace pluss::ai::audible {

// Full: every overlap. Same: as long as the signal. Valid: only where the two overlap completely.
enum class ConvolveMode { Full, Same, Valid };

// [..., samples] convolved with [..., taps]; the leading dimensions broadcast. Convolving with a room's impulse
// response puts the signal in that room.
::pluss::Series fft_convolve(const ::pluss::Series& signal, const ::pluss::Series& response,
                             ConvolveMode mode = ConvolveMode::Full);

}  // namespace pluss::ai::audible
