// Adopted from torchaudio.
#include "pluss/ai/audible/transforms/resample.h"

#include "../core/waveform.h"

#include <cmath>
#include <numbers>
#include <numeric>
#include <vector>

namespace pluss::ai::audible {

// Polyphase filtering: after dividing both rates by their common factor, every `from` input
// samples give `to` output samples, each through its own windowed-sinc filter.
Series resample(const Series& waveform, std::int64_t from, std::int64_t to, const ResampleOptions& options) {
  PLUSS_CHECK(from > 0 && to > 0, "audible::resample: sample rates must be positive.");
  PLUSS_CHECK(options.filter_width > 0 && options.rolloff > 0.0 && options.rolloff <= 1.0,
              "audible::resample: needs filter_width > 0 and 0 < rolloff <= 1.");
  const ScalarType given = waveform.scalar_type();
  const ScalarType type = detail::working_type(waveform, "audible::resample");
  if (from == to) return waveform;

  const std::int64_t common = std::gcd(from, to);
  const std::int64_t step = from / common;
  const std::int64_t phases = to / common;
  const double cutoff = static_cast<double>(std::min(step, phases)) * options.rolloff;
  const auto width = static_cast<std::int64_t>(
      std::ceil(static_cast<double>(options.filter_width) * static_cast<double>(step) / cutoff));
  const std::int64_t taps = 2 * width + step;
  const double limit = static_cast<double>(options.filter_width);

  // [taps, phases]: column p is the filter for output phase p
  const Series at = pluss::series::arange(static_cast<double>(-width), static_cast<double>(width + step), 1.0,
                                          ScalarType::Float64) / static_cast<double>(step);
  const Series shift = pluss::series::arange(0.0, static_cast<double>(phases), 1.0, ScalarType::Float64) /
                       static_cast<double>(-phases);
  Series t = (at.reshape({taps, 1}) + shift.reshape({1, phases})) * cutoff;
  t = t.clamp(-limit, limit);
  const Series window = (t * (std::numbers::pi / limit / 2.0)).cos().square();
  t = t * std::numbers::pi;
  const Series sinc = pluss::series::where(t.eq(0.0), pluss::series::ones_like(t), t.sin() / t);
  const Series filters = (sinc * window * (cutoff / static_cast<double>(step))).to(type).to(waveform.platform());

  const std::int64_t samples = waveform.size(-1);
  const Series x = waveform.to(type).reshape({-1, samples});
  const Config like = Config{}.with_dtype(type).with_platform(x.platform());
  const Series padded = pluss::series::zeros({x.size(0), width}, like)
                            .unite({x, pluss::series::zeros({x.size(0), width + step}, like)}, 1);
  const Series frames = padded.unfold(1, taps, step);  // [rows, frames, taps]
  const Series out = frames.matmul(filters).reshape({x.size(0), -1});
  // as many samples as the new rate fits into the same duration, rounded up
  const std::int64_t length = (phases * samples + step - 1) / step;

  std::vector<std::int64_t> shape(waveform.sizes().begin(), waveform.sizes().end());
  shape.back() = length;
  return out.slice(1, 0, length).reshape(shape).to(result_type(given, type));
}

}  // namespace pluss::ai::audible
