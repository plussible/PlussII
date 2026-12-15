#include <pluss/ai/insight.h>
#include <pluss/tils.h>

#include <iostream>
#include <string>

namespace insight = pluss::ai::insight;

// A small colour picture of 4 x 6 pixels: a ramp in each of three channels.
pluss::Series picture() {
  const auto at = pluss::series::arange(0, 72, pluss::Config{}.with_dtype(pluss::ScalarType::Float32));
  return (at * 3.0f).reshape({3, 4, 6}).to(pluss::ScalarType::UInt8);
}

// The shape as text, e.g. [3, 64, 64].
std::string shape(const pluss::Series& x) {
  return "[" + pluss::tils::OutputEngine::join(x.sizes(), ", ") + "]";
}

int main() {
  // columns sets how many are in a row: 3 pictures, 2 columns, so two rows with a gap.
  const auto pictures = picture().unsqueeze(0).expand({3, 3, 4, 6}).contiguous();
  std::cout << shape(insight::draw::grid(pictures, 2)) << "\n";
  std::cout << shape(insight::draw::grid(pictures, 1)) << "\n";
}
