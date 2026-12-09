#include "pluss/ai/audible/transforms/speed.h"

#include "pluss/ai/audible/transforms/resample.h"

#include <numeric>

namespace pluss::ai::audible {

Series speed(const Series& waveform, std::int64_t sample_rate, double factor) {
  const auto played = static_cast<std::int64_t>(factor * static_cast<double>(sample_rate));
  PLUSS_CHECK(sample_rate > 0 && played > 0, "audible::speed: sample_rate and factor must be positive.");
  const std::int64_t common = std::gcd(played, sample_rate);
  return resample(waveform, played / common, sample_rate / common);
}

}  // namespace pluss::ai::audible
