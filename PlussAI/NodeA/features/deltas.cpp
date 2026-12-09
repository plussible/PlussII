#include "pluss/ai/audible/features/deltas.h"

#include "../core/waveform.h"

#include <vector>

namespace pluss::ai::audible {

Series deltas(const Series& features, std::int64_t window) {
  const ScalarType type = detail::working_type(features, "audible::deltas");
  PLUSS_CHECK(window >= 3, "audible::deltas: window must be at least 3.");
  const std::int64_t half = (window - 1) / 2;
  const std::int64_t frames = features.size(-1);
  const Series x = features.to(type);
  std::vector<std::int64_t> edge(x.sizes().begin(), x.sizes().end());
  edge.back() = half;
  const Series padded = x.slice(-1, 0, 1).expand(edge).unite(
      {x, x.slice(-1, frames - 1, frames).expand(edge)}, x.dim() - 1, true);
  const std::int64_t taps = 2 * half + 1;
  const Series weights = detail::placed(detail::ramp(taps) - static_cast<double>(half), type, x.platform());
  const auto scale = static_cast<double>(half * (half + 1) * taps) / 3.0;
  const Series windows = padded.unfold(-1, taps, 1);  // [..., frames, taps]
  return ((windows * weights).sum(-1) / scale).to(result_type(features.scalar_type(), type));
}

}  // namespace pluss::ai::audible
