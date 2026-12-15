#include "pluss/ai/sonic/transforms/mulaw.h"

#include "../core/waveform.h"

#include <cmath>

namespace pluss::ai::sonic {

Series mulaw_encode(const Series& waveform, std::int64_t levels) {
  const ScalarType type = detail::working_type(waveform, "sonic::mulaw_encode");
  PLUSS_CHECK(levels > 1, "sonic::mulaw_encode: needs at least 2 levels.");
  const auto mu = static_cast<double>(levels - 1);
  const Series x = waveform.to(type);
  const Series squeezed = x.sign() * (x.abs() * mu).log1p() / std::log1p(mu);
  return ((squeezed + 1.0) * (mu / 2.0) + 0.5).to(ScalarType::Int64);
}

Series mulaw_decode(const Series& codes, std::int64_t levels, ScalarType type) {
  PLUSS_CHECK(codes.defined() && levels > 1, "sonic::mulaw_decode: needs codes and at least 2 levels.");
  PLUSS_CHECK(type == ScalarType::Float16 || type == ScalarType::BFloat16 || type == ScalarType::Float32 ||
                  type == ScalarType::Float64,
              "sonic::mulaw_decode: the samples are floating; " + std::string(pluss::codem::dtype_of(type).name) +
                  " cannot hold them.");
  ::pluss::ai::detail::require_dtype_on(codes.platform(), type, "sonic::mulaw_decode");
  const auto mu = static_cast<double>(levels - 1);
  const Series x = codes.to(type) * (2.0 / mu) - 1.0;
  return x.sign() * ((x.abs() * std::log1p(mu)).exp() - 1.0) / mu;
}

}  // namespace pluss::ai::sonic
