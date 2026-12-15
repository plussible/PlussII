#include <pluss/ai/insight.h>
#include <pluss/tils.h>

#include <iostream>
#include <string>

namespace insight = pluss::ai::insight;

// The values as text, in one line.
std::string values(const pluss::Series& x) {
  return pluss::tils::OutputEngine::join(x.to(pluss::ScalarType::Float32).flatten().items<float>(), " ");
}

int main() {
  // Values outside the range of the target are held to it when scaling.
  const auto loud = pluss::make_series({-0.5f, 0.5f, 1.5f}).reshape({1, 1, 3});
  std::cout << values(insight::to_dtype(loud, pluss::ScalarType::UInt8, true)) << "\n";
}
