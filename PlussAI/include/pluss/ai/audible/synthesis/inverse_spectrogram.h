#pragma once

// From a complex spectrum back to the waveform.

#include <pluss/ai/audible/features/spectrogram.h>

namespace pluss::ai::audible {

// [..., n_fft / 2 + 1, frames] complex to [..., samples], undoing spectrogram() made with the same options and
// `power` set to none. `length` is the number of samples to return; -1 takes what the frames cover.
::pluss::Series inverse_spectrogram(const ::pluss::Series& spectrum, const SpectrogramOptions& options = {},
                                    std::int64_t length = -1);

}  // namespace pluss::ai::audible
