// Adopted from torchaudio.
#include "pluss/ai/audible/transforms/stretch.h"

#include "../core/waveform.h"

#include <cmath>
#include <numbers>

namespace pluss::ai::audible {

Series time_stretch(const Series& spectrum, double rate, std::int64_t hop_length) {
  PLUSS_CHECK(spectrum.defined() && spectrum.dim() >= 2 &&
                  (spectrum.scalar_type() == ScalarType::Complex64 || spectrum.scalar_type() == ScalarType::Complex128),
              "audible::time_stretch: expected the complex spectrum [..., frequencies, frames]; make it with "
              "spectrogram() and options.power set to none.");
  PLUSS_CHECK(rate > 0 && hop_length > 0, "audible::time_stretch: rate and hop_length must be positive.");
  if (rate == 1.0) return spectrum;
  const ScalarType type = spectrum.scalar_type() == ScalarType::Complex64 ? ScalarType::Float32 : ScalarType::Float64;
  const auto where = spectrum.platform();
  const std::int64_t bins = spectrum.size(-2);
  const std::int64_t frames = spectrum.size(-1);
  const double turn = 2.0 * std::numbers::pi;

  // The phase a pure tone in each bin gains from one frame to the next, less its whole turns: only the angle matters,
  // and adding up hundreds of radians a frame would lose it to rounding in Float32.
  const Series gained =
      pluss::series::linspace(0.0, std::numbers::pi * static_cast<double>(hop_length), bins, ScalarType::Float64);
  const Series advance = detail::placed(gained - (gained / turn).floor() * turn, type, where).unsqueeze(-1);
  const auto steps = static_cast<std::int64_t>(std::ceil(static_cast<double>(frames) / rate));
  const Series at = detail::ramp(steps) * rate;  // the old frame each new one comes from, between two of them
  const Series before = at.floor();
  const Series alphas = detail::placed(at - before, type, where);
  const Series index = before.to(ScalarType::Int64).to(where);

  // two frames of silence, so that the frame after the last one exists
  std::vector<std::int64_t> pad(spectrum.sizes().begin(), spectrum.sizes().end());
  pad.back() = 2;
  const Series quiet = pluss::series::zeros(pad, Config{}.with_dtype(spectrum.scalar_type()).with_platform(where));
  const Series x = spectrum.unite({quiet}, spectrum.dim() - 1, true);
  const Series first = x.index_select(-1, index);
  const Series second = x.index_select(-1, index + 1);

  Series phase = second.angle() - first.angle() - advance;
  phase = phase - (phase / turn).round() * turn + advance;
  const Series start = spectrum.slice(-1, 0, 1).angle();
  const Series accumulated =
      start.unite({phase.slice(-1, 0, steps - 1)}, spectrum.dim() - 1, true).cumsum(-1);
  const Series magnitude = alphas * second.abs() + (alphas * -1.0 + 1.0) * first.abs();
  return pluss::series::polar(magnitude, accumulated);
}

}  // namespace pluss::ai::audible
