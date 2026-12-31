#pragma once

#include <pluss/export.h>
#include <string>

namespace pluss::codem {

// Exercise a small set of dense CPU spans from the linked SDK. A supported
// scalar fallback is valid. An incorrect numerical result fails the probe.
struct CpuDiagnostics {
  std::string report;
  bool passed;
};

[[nodiscard]] CODEM_API CpuDiagnostics cpu_diagnostics();

} // namespace pluss::codem
