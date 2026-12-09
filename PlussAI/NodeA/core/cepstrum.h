#pragma once

// From band energies to cepstral coefficients: a logarithm, then a cosine transform across the bands.

#include "waveform.h"

#include "pluss/ai/audible/features/decibels.h"

#include <cmath>
#include <numbers>

namespace pluss::ai::audible::detail {

// Keeps the logarithm of silence finite.
inline constexpr double kLogOffset = 1e-6;
// Cepstra are conventionally taken from at most this many decibels below the loudest value.
inline constexpr double kCepstrumTopDb = 80.0;

// The cosine transform of type II as a matrix, [bands, coefficients].
[[nodiscard]] inline Series cosine_transform(std::int64_t coefficients, std::int64_t bands, bool ortho) {
  const Series n = ramp(bands).reshape({bands, 1}) + 0.5;
  const Series k = ramp(coefficients).reshape({1, coefficients});
  const Series basis = (n.matmul(k) * (std::numbers::pi / static_cast<double>(bands))).cos();
  if (!ortho) return basis * 2.0;
  const double even = std::sqrt(2.0 / static_cast<double>(bands));
  // the first column is divided by sqrt(2) on top of the common scale
  const Series first = ramp(coefficients).eq(0.0).to(ScalarType::Float64) * (1.0 / std::numbers::sqrt2 - 1.0) + 1.0;
  return basis * (first * even).reshape({1, coefficients});
}

// [..., bands, frames] to [..., coefficients, frames]. `natural_log` instead of decibels.
[[nodiscard]] inline Series cepstrum(const Series& energies, std::int64_t coefficients, bool natural_log, bool ortho) {
  const Series logged = natural_log ? (energies + kLogOffset).log()
                                    : to_db(energies, 2.0, 1.0, 1e-10, kCepstrumTopDb);
  const Series basis = placed(cosine_transform(coefficients, energies.size(-2), ortho), energies.scalar_type(),
                              energies.platform());
  return logged.transpose(-1, -2).matmul(basis).transpose(-1, -2);
}

}  // namespace pluss::ai::audible::detail
