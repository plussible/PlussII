#include "pluss/ai/audible/features/spectrogram.h"

#include "../core/framing.h"

namespace pluss::ai::audible {

Series spectrogram(const Series& waveform, const SpectrogramOptions& o) {
  const ScalarType type = detail::working_type(waveform, "audible::spectrogram");
  const std::int64_t samples = waveform.size(-1);
  Series x = waveform.to(type).reshape({-1, samples});
  if (o.pad > 0) {
    const Series quiet = pluss::series::zeros({x.size(0), o.pad}, Config{}.with_dtype(type).with_platform(x.platform()));
    x = quiet.unite({x, quiet}, 1);
  }
  const auto [window_length, hop, window] = detail::framing_of(o, type, x.platform(), "audible::spectrogram");
  Series spec = x.stft(o.n_fft, hop, window_length, window, o.center,
                       o.edges == EdgeMode::Reflect ? "reflect" : "constant", o.normalize == Normalize::Frame,
                       /*onesided=*/true, /*return_complex=*/true);
  if (o.normalize == Normalize::Window) spec = spec / window.square().sum().sqrt();

  spec = spec.reshape(detail::shaped_like(waveform, 1, {spec.size(-2), spec.size(-1)}));
  if (!o.power) return spec;
  const Series magnitude = spec.abs();
  const Series out = *o.power == 1.0 ? magnitude : magnitude.pow(*o.power);
  return out.to(result_type(waveform.scalar_type(), type));
}

}  // namespace pluss::ai::audible
