#include "pluss/ai/audible/augment/convolve.h"

#include "../core/waveform.h"

#include <algorithm>

namespace pluss::ai::audible {

Series fft_convolve(const Series& signal, const Series& response, ConvolveMode mode) {
  const ScalarType type = detail::working_type(signal, "audible::fft_convolve");
  PLUSS_CHECK(response.defined() && response.dim() >= 1 && response.platform() == signal.platform(),
              "audible::fft_convolve: the response must be [..., taps] on the signal's platform.");
  PLUSS_CHECK(detail::working_type(response, "audible::fft_convolve") == type,
              "audible::fft_convolve: signal and response must compute in the same type; convert one with .to().");
  const std::int64_t samples = signal.size(-1);
  const std::int64_t taps = response.size(-1);
  const std::int64_t full = samples + taps - 1;
  const Series out =
      (signal.to(type).rfft(full, -1, "backward") * response.to(type).rfft(full, -1, "backward"))
          .irfft(full, -1, "backward");
  const std::int64_t length = mode == ConvolveMode::Full   ? full
                              : mode == ConvolveMode::Same ? samples
                                                           : std::max(samples, taps) - std::min(samples, taps) + 1;
  const std::int64_t start = (full - length) / 2;
  return out.slice(-1, start, start + length).to(result_type(signal.scalar_type(), type));
}

}  // namespace pluss::ai::audible
