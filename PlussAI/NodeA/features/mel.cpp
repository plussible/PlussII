#include "pluss/detail/result_read.h"
#include "pluss/ai/audible/features/mel.h"

#include "../core/filterbank.h"

#include <cmath>

namespace pluss::ai::audible {
namespace {

// Slaney's mel scale is linear below this frequency and logarithmic above it.
constexpr double kSlaneyStepHz = 200.0 / 3.0;
constexpr double kSlaneyBreakHz = 1000.0;
constexpr double kSlaneyBreakMel = kSlaneyBreakHz / kSlaneyStepHz;
const double kSlaneyLogStep = std::log(6.4) / 27.0;
// The HTK scale: mel = 2595 log10(1 + f / 700).
constexpr double kHtkFactor = 2595.0;
constexpr double kHtkCorner = 700.0;

[[nodiscard]] double to_mel_(double hz, MelScale scale) {
  if (scale == MelScale::Htk) return kHtkFactor * std::log10(1.0 + hz / kHtkCorner);
  return hz < kSlaneyBreakHz ? hz / kSlaneyStepHz : kSlaneyBreakMel + std::log(hz / kSlaneyBreakHz) / kSlaneyLogStep;
}

[[nodiscard]] Series to_hz_(const Series& mels, MelScale scale) {
  if (scale == MelScale::Htk) return ((mels * (std::log(10.0) / kHtkFactor)).exp() - 1.0) * kHtkCorner;
  const Series linear = mels * kSlaneyStepHz;
  const Series curved = ((mels - kSlaneyBreakMel) * kSlaneyLogStep).exp() * kSlaneyBreakHz;
  return pluss::series::where(mels.ge(kSlaneyBreakMel), curved, linear);
}

}  // namespace

Series mel_filters(std::int64_t n_freqs, std::int64_t sample_rate, const MelOptions& o, const Config& config) {
  PLUSS_CHECK(n_freqs > 1 && sample_rate > 0 && o.n_mels > 0, "audible::mel_filters: n_freqs, sample_rate and n_mels must be positive.");
  const double nyquist = static_cast<double>(sample_rate / 2);
  const double f_max = o.f_max > 0.0 ? o.f_max : nyquist;
  PLUSS_CHECK(o.f_min >= 0.0 && o.f_min < f_max, "audible::mel_filters: needs 0 <= f_min < f_max.");

  const Series mels = pluss::series::linspace(to_mel_(o.f_min, o.scale), to_mel_(f_max, o.scale), o.n_mels + 2,
                                              ScalarType::Float64);
  const Series points = to_hz_(mels, o.scale);
  Series bank = detail::triangles(points, n_freqs, nyquist);
  if (o.norm == MelNorm::Slaney) {
    bank = bank * ((points.slice(0, 2, o.n_mels + 2) - points.slice(0, 0, o.n_mels)).reciprocal() * 2.0);
  }
  {
    const ::pluss::detail::ResultRead checking;  // one yes-or-no, to decide whether to warn
    const bool empty = bank.amax(std::vector<std::int64_t>{0}, false).eq(0.0).any().item<bool>();
    PLUSS_ASK(!empty, "audible::mel_filters: at least one mel filter is all zeros. Lower n_mels or raise n_fft.");
  }
  return detail::placed(bank, config.dtype, config.platform);
}

Series mel_spectrogram(const Series& waveform, std::int64_t sample_rate, const SpectrogramOptions& spectrum,
                       const MelOptions& mel) {
  const ScalarType type = detail::working_type(waveform, "audible::mel_spectrogram");
  PLUSS_CHECK(spectrum.power.has_value(), "audible::mel_spectrogram: needs real energies or magnitudes; set a power.");
  const Series spec = spectrogram(waveform.to(type), spectrum);
  const Series bank = mel_filters(spec.size(-2), sample_rate, mel,
                                  Config{}.with_dtype(type).with_platform(waveform.platform()));
  return spec.transpose(-1, -2).matmul(bank).transpose(-1, -2).to(result_type(waveform.scalar_type(), type));
}

}  // namespace pluss::ai::audible
