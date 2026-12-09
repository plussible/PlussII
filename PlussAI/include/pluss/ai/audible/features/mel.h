#pragma once

// The mel scale: filter banks and mel spectrograms.

#include <pluss/ai/audible/features/spectrogram.h>

namespace pluss::ai::audible {

// The formula that spaces mel bands, and whether each triangular filter is divided by its width.
enum class MelScale { Htk, Slaney };
enum class MelNorm { None, Slaney };

struct MelOptions {
  std::int64_t n_mels = 128;
  double f_min = 0.0;
  double f_max = 0.0;  // 0: half the sample rate
  MelScale scale = MelScale::Htk;
  MelNorm norm = MelNorm::None;
};

// The triangular filter bank, [n_freqs, n_mels], placed and typed by `config`.
::pluss::Series mel_filters(std::int64_t n_freqs, std::int64_t sample_rate, const MelOptions& options = {},
                            const ::pluss::Config& config = {});

// [..., samples] to [..., n_mels, frames].
::pluss::Series mel_spectrogram(const ::pluss::Series& waveform, std::int64_t sample_rate,
                                const SpectrogramOptions& spectrum = {}, const MelOptions& mel = {});

}  // namespace pluss::ai::audible
