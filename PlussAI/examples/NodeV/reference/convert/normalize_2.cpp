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
  // One value for all channels, or one per channel.
  const auto image = pluss::series::full({3, 1, 2}, 0.5, pluss::ScalarType::Float32);
  std::cout << "one value  " << values(insight::normalize(image, {0.5}, {2.0})) << "\n";
  std::cout << "per channel " << values(insight::normalize(image, {0.0, 0.25, 0.5}, {1.0, 0.5, 0.25})) << "\n";
}
