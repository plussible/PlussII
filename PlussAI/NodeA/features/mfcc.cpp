#include "pluss/ai/audible/features/mfcc.h"

#include "../core/cepstrum.h"

namespace pluss::ai::audible {

Series mfcc(const Series& waveform, std::int64_t sample_rate, const MfccOptions& options,
            const SpectrogramOptions& spectrum, const MelOptions& mel) {
  const ScalarType type = detail::working_type(waveform, "audible::mfcc");
  PLUSS_CHECK(options.n_mfcc > 0 && options.n_mfcc <= mel.n_mels, "audible::mfcc: needs 0 < n_mfcc <= n_mels.");
  const Series energies = mel_spectrogram(waveform.to(type), sample_rate, spectrum, mel);
  return detail::cepstrum(energies, options.n_mfcc, options.log_mels, options.ortho)
      .to(result_type(waveform.scalar_type(), type));
}

}  // namespace pluss::ai::audible
