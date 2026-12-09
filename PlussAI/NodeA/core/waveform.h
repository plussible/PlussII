#pragma once

// What every operation on a waveform asks first, and how its constants are placed.

#include "pluss/ai/compute.h"

#include <pluss/core.h>

#include <string>

namespace pluss::ai::audible::detail {

// The floating type to compute in; refuses a waveform that is not floating. `who` names the operation.
[[nodiscard]] inline ScalarType working_type(const Series& waveform, const char* who) {
  PLUSS_CHECK(waveform.defined() && waveform.dim() >= 1, std::string(who) + ": expected a waveform of [..., samples].");
  const ScalarType type = waveform.scalar_type();
  PLUSS_CHECK(type == ScalarType::Float16 || type == ScalarType::BFloat16 || type == ScalarType::Float32 ||
                  type == ScalarType::Float64,
              std::string(who) + ": the waveform is " + std::string(pluss::codem::dtype_of(type).name) +
                  "; it must be floating. Load it normalised, or convert and scale it yourself.");
  return compute_type(waveform);
}

// Windows, filters and bases are small: they are computed on the CPU in Float64 and then placed.
[[nodiscard]] inline Series placed(const Series& values, ScalarType type, Platform platform) {
  ::pluss::ai::detail::require_dtype_on(platform, type, "audible");
  return values.to(type).to(platform);
}

// 0, 1, ... count - 1 in Float64.
[[nodiscard]] inline Series ramp(std::int64_t count) {
  return pluss::series::arange(0.0, static_cast<double>(count), 1.0, ScalarType::Float64);
}

}  // namespace pluss::ai::audible::detail
