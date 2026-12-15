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
  // The other modes on a 2 x 3 picture, padded one pixel all round.
  const auto image = pluss::make_series({1.0f, 2.0f, 3.0f, 4.0f, 5.0f, 6.0f}).reshape({1, 2, 3});
  std::cout << "Replicate\n" << values(insight::pad(image, {1, 1, 1, 1}, insight::PadMode::Replicate)) << "\n";
  std::cout << "Circular\n" << values(insight::pad(image, {1, 1, 1, 1}, insight::PadMode::Circular)) << "\n";
}
