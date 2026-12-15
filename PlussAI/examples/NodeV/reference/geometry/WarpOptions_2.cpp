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
  // fill is what shows where the turned picture does not cover the output.
  const auto image = pluss::series::full({1, 5, 5}, 100.0, pluss::ScalarType::UInt8);
  std::cout << "no fill  " << values(insight::rotate(image, 45.0)) << "\n";
  std::cout << "fill 255 " << values(insight::rotate(image, 45.0, {.fill = {255.0}})) << "\n";
}
