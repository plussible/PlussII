#include <pluss/ai/insight.h>
#include <pluss/tils.h>

#include <cstdint>
#include <iostream>
#include <string>

namespace insight = pluss::ai::insight;

// The values as text, in one line.
std::string values(const pluss::Series& x) {
  return pluss::tils::OutputEngine::join(x.to(pluss::ScalarType::Float32).flatten().items<float>(), " ");
}

int main() {
  // An angle between -45 and 45 degrees for each seed.
  const auto image = pluss::series::full({1, 5, 5}, 100.0, pluss::ScalarType::UInt8);
  for (const std::uint64_t seed : {1, 2, 3}) {
    std::cout << "seed " << seed << ": " << values(insight::random::rotate(image, 45.0, {}, seed)) << "\n";
  }
}
