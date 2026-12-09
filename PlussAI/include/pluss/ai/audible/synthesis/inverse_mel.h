#pragma once

// From mel bands back to linear frequencies.

#include <pluss/ai/audible/features/mel.h>

namespace pluss::ai::audible {

// [..., n_mels, frames] to [..., n_freqs, frames]: the smallest non-negative spectrum that gives these mel bands,
// as nearly as least squares allows. Pass the result to griffin_lim to hear it.
::pluss::Series inverse_mel(const ::pluss::Series& mel_spectrogram, std::int64_t n_freqs, std::int64_t sample_rate,
                            const MelOptions& options = {});

}  // namespace pluss::ai::audible
