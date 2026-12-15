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
  // Constant takes the value you give; the other modes ignore it.
  const auto row = pluss::make_series({1.0f, 2.0f, 3.0f}).reshape({1, 1, 3});
  std::cout << values(insight::pad(row, {1, 1, 0, 0}, insight::PadMode::Constant, 9.0)) << "\n";
  std::cout << values(insight::pad(row, {1, 1, 0, 0}, insight::PadMode::Reflect, 9.0)) << "\n";
}
