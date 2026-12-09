#include "pluss/ai/audible/synthesis/inverse_mel.h"

#include "../core/waveform.h"

namespace pluss::ai::audible {

Series inverse_mel(const Series& mel_spectrogram, std::int64_t n_freqs, std::int64_t sample_rate,
                   const MelOptions& options) {
  const ScalarType type = detail::working_type(mel_spectrogram, "audible::inverse_mel");
  PLUSS_CHECK(mel_spectrogram.dim() >= 2 && mel_spectrogram.size(-2) == options.n_mels,
              "audible::inverse_mel: expected [..., n_mels, frames] with n_mels = " + std::to_string(options.n_mels) + ".");
  const Series bank = mel_filters(n_freqs, sample_rate, options, Config{}.with_dtype(ScalarType::Float64));
  // The system is wider than it is tall: the pseudo-inverse gives its smallest solution, as torchaudio's solver does.
  const Series back = bank.transpose(0, 1).linearalg().pinverse();
  const Series out =
      detail::placed(back, type, mel_spectrogram.platform()).matmul(mel_spectrogram.to(type)).clamp_min(0.0);
  return out.to(result_type(mel_spectrogram.scalar_type(), type));
}

}  // namespace pluss::ai::audible
