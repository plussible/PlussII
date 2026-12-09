#pragma once

// What the audio models see: a log-mel spectrogram, each clip brought to zero mean and unit spread. It is computed
// where the waveform is, so on a GPU the whole path from samples to scores stays there.

#include <pluss/core.h>

#include <cstdint>

namespace pluss::ai::ice::models {

struct FrontEndOptions {
  std::int64_t sample_rate = 16000;  // of the clips the model is given
  std::int64_t n_fft = 400;
  std::int64_t hop_length = 160;
  std::int64_t n_mels = 64;
};

// [N, samples] or [N, 1, samples] to [N, n_mels, frames], where frames = 1 + samples / hop_length.
::pluss::Series front_end(const ::pluss::Series& waveforms, const FrontEndOptions& options = {});

}  // namespace pluss::ai::ice::models
