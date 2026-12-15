#include <pluss/ai/insight.h>
#include <pluss/tils.h>

#include <iostream>
#include <string>

namespace insight = pluss::ai::insight;

// Two pixels of three channels, as [3, 1, 2]: an orange (200, 90, 40) and a blue (30, 20, 230).
pluss::Series pixels() {
  return pluss::make_series({200, 30, 90, 20, 40, 230}).reshape({3, 1, 2}).to(pluss::ScalarType::UInt8);
}

// The values as text, in one line.
std::string values(const pluss::Series& x) {
  return pluss::tils::OutputEngine::join(x.to(pluss::ScalarType::Float32).flatten().items<float>(), " ");
}

// The shape as text, e.g. [3, 64, 64].
std::string shape(const pluss::Series& x) {
  return "[" + pluss::tils::OutputEngine::join(x.sizes(), ", ") + "]";
}

int main() {
  // Float64 is the same as Float32 in a wider type; a whole batch converts at once.
  const auto batch = pixels().unsqueeze(0);
  const auto out = insight::to_dtype(batch, pluss::ScalarType::Float64, true);
  std::cout << shape(out) << ", Float64 " << (out.scalar_type() == pluss::ScalarType::Float64) << "\n";
  std::cout << "highest " << values(out.max()) << "\n";
}
