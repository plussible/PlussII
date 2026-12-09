#include "pluss/ai/audible/transforms/pitch.h"

#include "pluss/ai/audible/synthesis/inverse_spectrogram.h"
#include "pluss/ai/audible/transforms/resample.h"
#include "pluss/ai/audible/transforms/stretch.h"

#include "../core/waveform.h"

#include <cmath>

namespace pluss::ai::audible {

Series pitch_shift(const Series& waveform, std::int64_t sample_rate, std::int64_t steps, const PitchOptions& o) {
  const ScalarType type = detail::working_type(waveform, "audible::pitch_shift");
  PLUSS_CHECK(sample_rate > 0 && o.bins_per_octave > 0, "audible::pitch_shift: sample_rate and bins_per_octave must be "
                                                        "positive.");
  const double rate = std::pow(2.0, -static_cast<double>(steps) / static_cast<double>(o.bins_per_octave));
  SpectrogramOptions frames{.n_fft = o.n_fft, .win_length = o.win_length};
  frames.hop_length = o.hop_length > 0 ? o.hop_length : o.n_fft / 4;
  frames.power = std::nullopt;

  const std::int64_t samples = waveform.size(-1);
  const Series x = waveform.to(type);
  // longer or shorter at the same pitch, then resampled back to the old length, which moves the pitch
  const Series stretched = inverse_spectrogram(
      time_stretch(spectrogram(x, frames), rate, frames.hop_length), frames,
      std::llround(static_cast<double>(samples) / rate));
  Series out = resample(stretched, static_cast<std::int64_t>(static_cast<double>(sample_rate) / rate), sample_rate);
  if (out.size(-1) >= samples) {
    out = out.slice(-1, 0, samples);
  } else {
    std::vector<std::int64_t> pad(out.sizes().begin(), out.sizes().end());
    pad.back() = samples - pad.back();
    const Series quiet = pluss::series::zeros(pad, Config{}.with_dtype(type).with_platform(out.platform()));
    out = out.unite({quiet}, out.dim() - 1, true);
  }
  return out.to(result_type(waveform.scalar_type(), type));
}

}  // namespace pluss::ai::audible
