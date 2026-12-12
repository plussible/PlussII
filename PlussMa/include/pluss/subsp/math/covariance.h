#pragma once

#include "pluss/codem/series_factory.h"
#include "CodeM/core/Errors.h"

#include <cmath>
#include <stdexcept>
#include <string>
#include <string_view>

namespace pluss::subsp::math {

// Canonical covariance contracts shared by statistics and scientific domains.
// Matrix work remains batched and backend-local; only contract predicates
// reduce to a host boolean.
inline void cov_check(const Series &covariance,
                      std::string_view where = "cov_check") {
  PLUSS_CHECK(covariance.defined(),
              std::string(where) + ": expected a defined covariance");
  PLUSS_CHECK(covariance.dtype().is_floating(),
              std::string(where) +
                  ": covariance must have a real floating dtype");
  PLUSS_CHECK(covariance.dim() >= 2 &&
                  covariance.size(-2) == covariance.size(-1),
              std::string(where) + ": covariance must have shape [..., n, n]");
  PLUSS_CHECK(covariance.isfinite().all().item<bool>(),
              std::string(where) + ": covariance values must be finite");
}

[[nodiscard]] inline bool cov_is_sym(const Series &covariance,
                                     double rtol = 1e-6, double atol = 1e-8) {
  cov_check(covariance, "cov_is_sym");
  PLUSS_CHECK(rtol >= 0.0 && std::isfinite(rtol) && atol >= 0.0 &&
                  std::isfinite(atol),
              "cov_is_sym: tolerances must be finite and non-negative");
  return covariance.allclose(covariance.transpose(-2, -1), rtol, atol);
}

[[nodiscard]] inline Series cov_sym(const Series &covariance) {
  cov_check(covariance, "cov_sym");
  return covariance.add(covariance.transpose(-2, -1)).mul(0.5);
}

[[nodiscard]] inline Series cov_diag(const Series &covariance) {
  cov_check(covariance, "cov_diag");
  const auto width = covariance.size(-1);
  const Config cfg = Config{}
                         .with_dtype(covariance.scalar_type())
                         .with_platform(covariance.platform());
  return covariance.mul(pluss::series::eye(width, cfg)).sum(-1, false);
}

[[nodiscard]] inline Series cov_jitter(const Series &covariance,
                                       double jitter) {
  PLUSS_CHECK(jitter >= 0.0 && std::isfinite(jitter),
              "cov_jitter: jitter must be finite and non-negative");
  const Series symmetric = cov_sym(covariance);
  if (jitter == 0.0)
    return symmetric;
  const auto width = symmetric.size(-1);
  const Config cfg = Config{}
                         .with_dtype(symmetric.scalar_type())
                         .with_platform(symmetric.platform());
  return symmetric.add(pluss::series::eye(width, cfg).mul(jitter));
}

} // namespace pluss::subsp::math
