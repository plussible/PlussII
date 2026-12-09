#include "pluss/ai/audible/augment/fade.h"

#include "../core/waveform.h"

#include <numbers>

namespace pluss::ai::audible {
namespace {

// The envelope over `count` samples, rising from 0 to 1 (or falling from 1 to 0).
[[nodiscard]] Series ramp_shape_(FadeShape shape, std::int64_t count, bool rising) {
  const Series t = pluss::series::linspace(0.0, 1.0, count, ScalarType::Float64);
  const double pi = std::numbers::pi;
  Series out = rising ? t : t * -1.0 + 1.0;
  if (shape == FadeShape::Exponential) {
    out = rising ? ((t - 1.0) * std::numbers::ln2).exp() * t : (t * -std::numbers::ln2).exp() * (t * -1.0 + 1.0);
  } else if (shape == FadeShape::Logarithmic) {
    out = (rising ? t + 0.1 : t * -1.0 + 1.1).log10() + 1.0;
  } else if (shape == FadeShape::QuarterSine) {
    out = (rising ? t * (pi / 2) : t * (pi / 2) + pi / 2).sin();
  } else if (shape == FadeShape::HalfSine) {
    out = (rising ? t * pi - pi / 2 : t * pi + pi / 2).sin() * 0.5 + 0.5;
  }
  return out.clamp(0.0, 1.0);
}

}  // namespace

Series fade(const Series& waveform, const FadeOptions& options) {
  const ScalarType type = detail::working_type(waveform, "audible::fade");
  const std::int64_t samples = waveform.size(-1);
  PLUSS_CHECK(options.in_samples >= 0 && options.in_samples <= samples && options.out_samples >= 0 &&
                  options.out_samples <= samples,
              "audible::fade: the fades must be between 0 and the number of samples (" + std::to_string(samples) + ").");
  Series out = waveform.to(type);
  const auto times = [&](std::int64_t count, bool rising) {
    if (count == 0) return;
    const Series flat = pluss::series::ones({samples - count}, Config{}.with_dtype(ScalarType::Float64));
    const Series part = ramp_shape_(options.shape, count, rising);
    const Series envelope = rising ? part.unite({flat}, 0, true) : flat.unite({part}, 0, true);
    out = out * detail::placed(envelope, type, waveform.platform());
  };
  times(options.in_samples, true);
  times(options.out_samples, false);
  return out.to(result_type(waveform.scalar_type(), type));
}

}  // namespace pluss::ai::audible
