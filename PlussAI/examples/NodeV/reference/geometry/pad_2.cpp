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
  // A fill value other than 0, for pictures in 0..255.
  const auto image = pluss::series::full({1, 1, 2}, 100.0, pluss::ScalarType::UInt8);
  std::cout << values(insight::pad(image, {1, 1, 1, 1}, insight::PadMode::Constant, 255.0)) << "\n";
}
