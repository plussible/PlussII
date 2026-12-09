#include "pluss/ai/audible/metrics.h"

#include "../core/waveform.h"

#include <cmath>

namespace pluss::ai::audible {
namespace {

// The estimate and truth in one working type, checked to be comparable.
[[nodiscard]] std::pair<Series, Series> pair_(const Series& estimate, const Series& truth, const char* who) {
  const ScalarType type = detail::working_type(estimate, who);
  PLUSS_CHECK(truth.defined() && truth.sizes() == estimate.sizes() && truth.platform() == estimate.platform() &&
                  detail::working_type(truth, who) == type,
              std::string(who) + ": estimate and truth must match in shape, type and platform.");
  return {estimate.to(type), truth.to(type)};
}

[[nodiscard]] Series decibels_(const Series& wanted, const Series& rest) {
  return (wanted.square().sum(-1) / rest.square().sum(-1)).log10() * 10.0;
}

}  // namespace

Series snr(const Series& estimate, const Series& truth) {
  const auto [e, t] = pair_(estimate, truth, "audible::snr");
  return decibels_(t, t - e);
}

Series si_sdr(const Series& estimate, const Series& truth) {
  const auto [e, t] = pair_(estimate, truth, "audible::si_sdr");
  // the part of the estimate that lies along the truth
  const Series along = t * ((e * t).sum(-1) / t.square().sum(-1)).unsqueeze(-1);
  return decibels_(along, e - along);
}

}  // namespace pluss::ai::audible
