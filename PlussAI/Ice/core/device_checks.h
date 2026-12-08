#pragma once

// What every Ice training path asks before putting values on a device, so that the refusal is the same everywhere and
// says what to do about it.

#include "pluss/nn.h"

#include <string>
#include <string_view>

namespace pluss::ai::ice::detail {

// `what` names the thing that has the dtype: "the data", "execution.precision", ...
inline void require_dtype_on(Platform platform, ScalarType dtype, std::string_view what) {
  PLUSS_CHECK(platform != pluss::pMPS || (dtype != ScalarType::Float64 && dtype != ScalarType::Complex128),
              "pluss::ai::ice: " + std::string(what) + " is " +
                  (dtype == ScalarType::Float64 ? "Float64" : "Complex128") +
                  ", which MPS does not support. Reduce it to Float32 (x.to(pluss::ScalarType::Float32)), or train on "
                  "the CPU (execution.platform = TrainPlatform::CPU) or on CUDA.");
}

// `x` moved to `platform`; an undefined Series stays as it is.
[[nodiscard]] inline Series on_platform(const Series& x, Platform platform, std::string_view what = "the data") {
  if (!x.defined()) return x;
  require_dtype_on(platform, x.scalar_type(), what);
  return x.to(platform);
}

}  // namespace pluss::ai::ice::detail
