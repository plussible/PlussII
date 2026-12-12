#pragma once

// The one place that words an operation with no GPU kernel, for every GPU platform: the error raised by default, and the
// warning given once when the CPU route has been allowed. A caller names only the platform ("CUDA" or "MPS") and the
// operation; the switch the message points to is PLUSS_<platform>_ALLOW_CPU_BRIDGE unless the caller has one of its own.

#include <mutex>
#include <set>
#include <string>
#include <string_view>

#include "CodeM/core/Errors.h"

namespace pluss::codem::gpu_fallback {

inline std::string switch_name(std::string_view platform, std::string_view own_switch) {
  return own_switch.empty() ? "PLUSS_" + std::string(platform) + "_ALLOW_CPU_BRIDGE" : std::string(own_switch);
}

// Raised when an operation has no GPU kernel and the CPU route is not allowed (the default).
inline std::string error_message(std::string_view platform, std::string_view op, std::string_view own_switch = {}) {
  return std::string(platform) + ": '" + std::string(op) +
         "' has no GPU kernel implementation yet. Please move the Series to the CPU with .to(Platform::CPU), or set " +
         switch_name(platform, own_switch) + "=1";
}

// Given once per platform and operation when the CPU route has been allowed.
inline std::string warning_message(std::string_view platform, std::string_view op, std::string_view own_switch = {}) {
  return std::string(platform) + ": '" + std::string(op) +
         "' has no GPU kernel implementation yet, so it runs on the CPU, not the GPU (warned once per operation; " +
         switch_name(platform, own_switch) + "=1 allows it)";
}

inline void warn_once(std::string_view platform, std::string_view op, std::string_view own_switch = {}) {
  static std::mutex mutex;
  static std::set<std::string> warned;
  {
    const std::lock_guard<std::mutex> lock(mutex);
    if (!warned.insert(std::string(platform) + "/" + std::string(op)).second) return;
  }
  pluss::codem::warn(warning_message(platform, op, own_switch));
}

}  // namespace pluss::codem::gpu_fallback
