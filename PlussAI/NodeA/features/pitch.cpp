#include "pluss/ai/audible/features/pitch.h"

#include "../core/framing.h"

#include <algorithm>
#include <cmath>
#include <vector>

namespace pluss::ai::audible {
namespace {

// Keeps silence from dividing by zero.
constexpr double kEnergyFloor = 1e-9;
// A peak in the shorter half of the lags wins if it reaches this share of the best: it avoids octave errors.
constexpr double kHalfPreference = 0.99;

// How alike the signal is to itself `lag` samples later, frame by frame: [rows, frames, lags].
[[nodiscard]] Series correlations_(const Series& x, std::int64_t lags, std::int64_t frame, std::int64_t frames) {
  std::vector<Series> columns;
  columns.reserve(static_cast<std::size_t>(lags));
  const std::int64_t length = x.size(-1);
  for (std::int64_t lag = 1; lag <= lags; ++lag) {
    const Series first = x.slice(-1, 0, length - lag).unfold(-1, frame, frame).slice(-2, 0, frames);
    const Series second = x.slice(-1, lag, length).unfold(-1, frame, frame).slice(-2, 0, frames);
    const Series a = first.square().sum(-1).sqrt() + kEnergyFloor;
    const Series b = second.square().sum(-1).sqrt() + kEnergyFloor;
    columns.push_back(((first * second).sum(-1) / a.square() / b.square()).unsqueeze(-1));
  }
  Series out = columns.front();
  if (lags > 1) {
    std::vector<Series> rest(columns.begin() + 1, columns.end());
    out = out.unite(rest, out.dim() - 1, true);
  }
  return out;
}

}  // namespace

Series detect_pitch(const Series& waveform, std::int64_t sample_rate, const PitchSearch& search) {
  const ScalarType type = detail::working_type(waveform, "audible::detect_pitch");
  PLUSS_CHECK(sample_rate > 0 && search.frame_seconds > 0 && search.smoothing > 0 && search.low_hz > 0 &&
                  search.high_hz > search.low_hz,
              "audible::detect_pitch: needs positive settings with low_hz < high_hz.");
  const auto lags = static_cast<std::int64_t>(std::ceil(static_cast<double>(sample_rate) / search.low_hz));
  const auto frame = static_cast<std::int64_t>(std::ceil(static_cast<double>(sample_rate) * search.frame_seconds));
  const std::int64_t length = waveform.size(-1);
  const std::int64_t frames = (length + frame - 1) / frame;
  const auto shortest = static_cast<std::int64_t>(std::ceil(static_cast<double>(sample_rate) / search.high_hz));
  PLUSS_CHECK(shortest < lags / 2, "audible::detect_pitch: high_hz is too low for this sample rate and low_hz.");

  Series x = waveform.to(type).reshape({-1, length});
  const auto where = x.platform();
  const Series quiet = pluss::series::zeros({x.size(0), lags + frames * frame - length},
                                            Config{}.with_dtype(type).with_platform(where));
  x = x.unite({quiet}, 1, true);
  const Series alike = correlations_(x, lags, frame, frames);

  const auto best_in = [&](std::int64_t until) {
    const Series part = alike.slice(-1, shortest, until);
    return std::pair<Series, Series>{part.amax(std::vector<std::int64_t>{-1}, false), part.argmax(-1)};
  };
  const auto [all_value, all_index] = best_in(lags);
  const auto [half_value, half_index] = best_in(lags / 2);
  const Series use_half = half_value.gt(all_value * kHalfPreference);
  Series period = pluss::series::where(use_half, half_index, all_index) + (shortest + 1);

  // running median of the periods; the start is padded with the first value past the pad
  const std::int64_t pad = (search.smoothing - 1) / 2;
  if (pad > 0) {
    PLUSS_CHECK(pad < period.size(-1), "audible::detect_pitch: too few frames for this `smoothing`; lower it.");
    const Series head = period.slice(-1, 0, 1).expand({period.size(0), pad});
    period = head.unite({period}, 1, true);
  }
  PLUSS_CHECK(period.size(-1) >= search.smoothing,
              "audible::detect_pitch: the signal is shorter than the smoothing window; use a smaller `smoothing`.");
  const Series windows = period.unfold(-1, search.smoothing, 1);
  const Series median = windows.sort(-1).select(-1, (search.smoothing - 1) / 2);
  const Series hertz = (median.to(type) + kEnergyFloor).reciprocal() * static_cast<double>(sample_rate);
  return hertz.reshape(detail::shaped_like(waveform, 1, {hertz.size(-1)})).to(result_type(waveform.scalar_type(), type));
}

}  // namespace pluss::ai::audible
