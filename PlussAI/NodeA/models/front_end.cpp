#include "pluss/ai/ice/models/audible/front_end.h"

#include "pluss/ai/audible/features/mel.h"

namespace pluss::ai::ice::models {
namespace {

// Keeps the logarithm of silence and the spread of a silent clip away from zero.
constexpr double kFloor = 1e-6;

}  // namespace

::pluss::Series front_end(const ::pluss::Series& waveforms, const FrontEndOptions& options) {
  PLUSS_CHECK(waveforms.defined() && (waveforms.dim() == 2 || (waveforms.dim() == 3 && waveforms.size(1) == 1)),
              "pluss::ai::ice::models::front_end: expected clips [N, samples] or [N, 1, samples] (one channel)");
  const ::pluss::Series flat = waveforms.reshape({waveforms.size(0), waveforms.size(-1)});
  const ::pluss::Series energies =
      ::pluss::ai::audible::mel_spectrogram(flat, options.sample_rate,
                                            {.n_fft = options.n_fft, .hop_length = options.hop_length},
                                            {.n_mels = options.n_mels});
  const ::pluss::Series logged = (energies + kFloor).log().reshape({flat.size(0), -1});
  const ::pluss::Series centred = logged - logged.mean(1, true);
  const ::pluss::Series spread = centred.square().mean(1, true).sqrt() + kFloor;
  return (centred / spread).reshape({flat.size(0), options.n_mels, energies.size(-1)});
}

}  // namespace pluss::ai::ice::models
