#include <pluss/ai/insight.h>
#include <pluss/tils.h>

#include <cstdint>
#include <iostream>
#include <string>

namespace insight = pluss::ai::insight;

// The shape as text, e.g. [3, 64, 64].
std::string shape(const pluss::Series& x) {
  return "[" + pluss::tils::OutputEngine::join(x.sizes(), ", ") + "]";
}

int main() {
  // A window of random area and shape, resized to 8 x 8.
  const auto image = pluss::series::zeros({3, 64, 64}, pluss::ScalarType::UInt8);
  for (const std::uint64_t seed : {1, 2, 3}) {
    std::cout << shape(insight::random::resized_crop(image, {8, 8}, {}, {}, seed)) << "\n";
  }
}
