#include <pluss/ai/insight.h>
#include <pluss/tils.h>

#include <iostream>
#include <string>

namespace insight = pluss::ai::insight;

// The shape as text, e.g. [3, 64, 64].
std::string shape(const pluss::Series& x) {
  return "[" + pluss::tils::OutputEngine::join(x.sizes(), ", ") + "]";
}

int main() {
  // expand grows the output until it holds the whole turned picture.
  const auto image = pluss::series::full({1, 4, 6}, 100.0, pluss::ScalarType::UInt8);
  std::cout << "not expanded " << shape(insight::rotate(image, 90.0)) << "\n";
  std::cout << "expanded     " << shape(insight::rotate(image, 90.0, {.expand = true})) << "\n";
}
