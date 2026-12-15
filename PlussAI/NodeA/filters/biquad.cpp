#include "pluss/ai/sonic/filters/biquad.h"

#include "pluss/ai/sonic/filters/lfilter.h"

#include "../core/waveform.h"

#include <array>
#include <cmath>
#include <numbers>

namespace pluss::ai::sonic {
namespace {

struct Corner {
  double cosine;
  double alpha;
};

[[nodiscard]] Corner corner_(std::int64_t sample_rate, double frequency, double q, const char* who) {
  PLUSS_CHECK(sample_rate > 0 && frequency > 0 && q > 0 && 2 * frequency < static_cast<double>(sample_rate),
              std::string(who) + ": needs q > 0 and a frequency between 0 and half the sample rate.");
  const double w0 = 2.0 * std::numbers::pi * frequency / static_cast<double>(sample_rate);
  return {std::cos(w0), std::sin(w0) / 2.0 / q};
}

[[nodiscard]] Series run_(const Series& waveform, std::array<double, 3> b, std::array<double, 3> a) {
  return lfilter(waveform, {a[0], a[1], a[2]}, {b[0], b[1], b[2]});
}

// A shelf raises one side of the corner; `side` is +1 for the high side and -1 for the low one.
[[nodiscard]] Series shelf_(const Series& waveform, const Corner& at, double gain_db, double side) {
  const double amplitude = std::pow(10.0, gain_db / 40.0);
  const double slope = 2.0 * std::sqrt(amplitude) * at.alpha;
  const double minus = (amplitude - 1) * at.cosine * side;
  const double plus = (amplitude + 1) * at.cosine * side;
  return run_(waveform,
              {amplitude * ((amplitude + 1) + minus + slope), -2 * side * amplitude * ((amplitude - 1) + plus),
               amplitude * ((amplitude + 1) + minus - slope)},
              {(amplitude + 1) - minus + slope, 2 * side * ((amplitude - 1) - plus), (amplitude + 1) - minus - slope});
}

}  // namespace

Series lowpass(const Series& waveform, std::int64_t sample_rate, double cutoff, double q) {
  (void)detail::working_type(waveform, "sonic::lowpass");
  const auto [c, alpha] = corner_(sample_rate, cutoff, q, "sonic::lowpass");
  return run_(waveform, {(1 - c) / 2, 1 - c, (1 - c) / 2}, {1 + alpha, -2 * c, 1 - alpha});
}

Series highpass(const Series& waveform, std::int64_t sample_rate, double cutoff, double q) {
  (void)detail::working_type(waveform, "sonic::highpass");
  const auto [c, alpha] = corner_(sample_rate, cutoff, q, "sonic::highpass");
  return run_(waveform, {(1 + c) / 2, -1 - c, (1 + c) / 2}, {1 + alpha, -2 * c, 1 - alpha});
}

Series bandpass(const Series& waveform, std::int64_t sample_rate, double centre, double q) {
  (void)detail::working_type(waveform, "sonic::bandpass");
  const auto [c, alpha] = corner_(sample_rate, centre, q, "sonic::bandpass");
  return run_(waveform, {alpha, 0.0, -alpha}, {1 + alpha, -2 * c, 1 - alpha});
}

Series bandreject(const Series& waveform, std::int64_t sample_rate, double centre, double q) {
  (void)detail::working_type(waveform, "sonic::bandreject");
  const auto [c, alpha] = corner_(sample_rate, centre, q, "sonic::bandreject");
  return run_(waveform, {1.0, -2 * c, 1.0}, {1 + alpha, -2 * c, 1 - alpha});
}

Series treble(const Series& waveform, std::int64_t sample_rate, double gain_db, double corner, double q) {
  (void)detail::working_type(waveform, "sonic::treble");
  return shelf_(waveform, corner_(sample_rate, corner, q, "sonic::treble"), gain_db, 1.0);
}

Series bass(const Series& waveform, std::int64_t sample_rate, double gain_db, double corner, double q) {
  (void)detail::working_type(waveform, "sonic::bass");
  return shelf_(waveform, corner_(sample_rate, corner, q, "sonic::bass"), gain_db, -1.0);
}

}  // namespace pluss::ai::sonic
