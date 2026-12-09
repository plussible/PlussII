#include "pluss/ai/audible/transforms/mulaw.h"

#include "../core/waveform.h"

#include <cmath>

namespace pluss::ai::audible {

Series mulaw_encode(const Series& waveform, std::int64_t levels) {
  const ScalarType type = detail::working_type(waveform, "audible::mulaw_encode");
  PLUSS_CHECK(levels > 1, "audible::mulaw_encode: needs at least 2 levels.");
  const auto mu = static_cast<double>(levels - 1);
  const Series x = waveform.to(type);
  const Series squeezed = x.sign() * (x.abs() * mu).log1p() / std::log1p(mu);
  return ((squeezed + 1.0) * (mu / 2.0) + 0.5).to(ScalarType::Int64);
}

Series mulaw_decode(const Series& codes, std::int64_t levels, ScalarType type) {
  PLUSS_CHECK(codes.defined() && levels > 1, "audible::mulaw_decode: needs codes and at least 2 levels.");
  ::pluss::ai::detail::require_dtype_on(codes.platform(), type, "audible::mulaw_decode");
  const auto mu = static_cast<double>(levels - 1);
  const Series x = codes.to(type) * (2.0 / mu) - 1.0;
  return x.sign() * ((x.abs() * std::log1p(mu)).exp() - 1.0) / mu;
}

}  // namespace pluss::ai::audible
