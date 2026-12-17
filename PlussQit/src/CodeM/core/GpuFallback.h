#pragma once

// The one place that words an operation with no GPU kernel, for every GPU platform. A caller names only the platform
// ("CUDA" or "MPS") and the operation. GPU work stays on the GPU until the caller moves it, so there is no CPU route to
// switch on.

#include <string>
#include <string_view>

#include "CodeM/core/Errors.h"

namespace pluss::codem::gpu_fallback {

// `op` is the name of a public method or function; pass nothing where no public name is at hand, never an internal one.
inline std::string error_message(std::string_view platform, std::string_view op = {}) {
  const std::string what = op.empty() ? std::string("this operation") : "'" + std::string(op) + "'";
  return std::string(platform) + ": " + what +
         " has no GPU kernel implementation yet. Please move the Series to the CPU with .to(Platform::CPU) to run it there";
}

}  // namespace pluss::codem::gpu_fallback
