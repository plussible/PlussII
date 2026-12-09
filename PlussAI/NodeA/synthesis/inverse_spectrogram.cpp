#include "pluss/ai/audible/synthesis/inverse_spectrogram.h"

#include "../core/framing.h"

namespace pluss::ai::audible {

Series inverse_spectrogram(const Series& spectrum, const SpectrogramOptions& o, std::int64_t length) {
  PLUSS_CHECK(spectrum.defined() && spectrum.dim() >= 2 &&
                  (spectrum.scalar_type() == ScalarType::Complex64 || spectrum.scalar_type() == ScalarType::Complex128),
              "audible::inverse_spectrogram: expected the complex spectrum, [..., n_fft / 2 + 1, frames]; make it with "
              "spectrogram() and options.power set to none. Magnitudes alone go to griffin_lim().");
  PLUSS_CHECK(length == -1 || length > 0, "audible::inverse_spectrogram: length must be -1 or positive.");
  const ScalarType type = spectrum.scalar_type() == ScalarType::Complex64 ? ScalarType::Float32 : ScalarType::Float64;
  const auto [window_length, hop, window] =
      detail::framing_of(o, type, spectrum.platform(), "audible::inverse_spectrogram");

  Series x = spectrum.reshape({-1, spectrum.size(-2), spectrum.size(-1)});
  if (o.normalize == Normalize::Window) x = x * window.square().sum().sqrt();
  Series wave = x.istft(o.n_fft, hop, window_length, window, o.center, o.normalize == Normalize::Frame,
                        /*onesided=*/true, length > 0 ? length + 2 * o.pad : -1);
  if (length > 0 && o.pad > 0) wave = wave.slice(1, o.pad, wave.size(1) - o.pad);
  return wave.reshape(detail::shaped_like(spectrum, 2, {wave.size(-1)}));
}

}  // namespace pluss::ai::audible
