#include "pluss/ai/audible/features/lfcc.h"

#include "../core/cepstrum.h"
#include "../core/filterbank.h"

namespace pluss::ai::audible {

Series linear_filters(std::int64_t n_freqs, std::int64_t sample_rate, const LfccOptions& o, const Config& config) {
  PLUSS_CHECK(n_freqs > 1 && sample_rate > 0 && o.n_filters > 0,
              "audible::linear_filters: n_freqs, sample_rate and n_filters must be positive.");
  const double nyquist = static_cast<double>(sample_rate / 2);
  const double f_max = o.f_max > 0.0 ? o.f_max : nyquist;
  PLUSS_CHECK(o.f_min >= 0.0 && o.f_min < f_max, "audible::linear_filters: needs 0 <= f_min < f_max.");
  const Series corners = pluss::series::linspace(o.f_min, f_max, o.n_filters + 2, ScalarType::Float64);
  return detail::placed(detail::triangles(corners, n_freqs, nyquist), config.dtype, config.platform);
}

Series lfcc(const Series& waveform, std::int64_t sample_rate, const LfccOptions& options,
            const SpectrogramOptions& spectrum) {
  const ScalarType type = detail::working_type(waveform, "audible::lfcc");
  PLUSS_CHECK(options.n_lfcc > 0 && options.n_lfcc <= options.n_filters, "audible::lfcc: needs 0 < n_lfcc <= n_filters.");
  PLUSS_CHECK(spectrum.power.has_value(), "audible::lfcc: needs real energies or magnitudes; set a power.");
  const Series spec = spectrogram(waveform.to(type), spectrum);
  const Series bank = linear_filters(spec.size(-2), sample_rate, options,
                                     Config{}.with_dtype(type).with_platform(waveform.platform()));
  const Series energies = spec.transpose(-1, -2).matmul(bank).transpose(-1, -2);
  return detail::cepstrum(energies, options.n_lfcc, options.log_linear, options.ortho)
      .to(result_type(waveform.scalar_type(), type));
}

}  // namespace pluss::ai::audible
