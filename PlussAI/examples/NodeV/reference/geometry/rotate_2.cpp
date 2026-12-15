#include <pluss/ai/insight.h>
#include <pluss/tils.h>

#include <iostream>
#include <string>

namespace insight = pluss::ai::insight;

// A grey picture of 4 x 6 pixels numbered 0 to 23, row by row.
pluss::Series numbers() {
  return pluss::series::arange(0, 24, pluss::Config{}.with_dtype(pluss::ScalarType::Float32)).reshape({1, 4, 6}).to(pluss::ScalarType::UInt8);
}

// The shape as text, e.g. [3, 64, 64].
std::string shape(const pluss::Series& x) {
  return "[" + pluss::tils::OutputEngine::join(x.sizes(), ", ") + "]";
}

int main() {
  // expand keeps the corners that would be cut off.
  std::cout << shape(insight::rotate(numbers(), 90.0)) << " " << shape(insight::rotate(numbers(), 90.0, {.expand = true})) << "\n";
  std::cout << shape(insight::rotate(numbers(), 45.0)) << " " << shape(insight::rotate(numbers(), 45.0, {.expand = true})) << "\n";
}
