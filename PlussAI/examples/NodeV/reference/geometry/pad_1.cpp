#include <pluss/ai/insight.h>
#include <pluss/tils.h>

#include <iostream>
#include <string>

namespace insight = pluss::ai::insight;

// The values as text, in one line.
std::string values(const pluss::Series& x) {
  return pluss::tils::OutputEngine::join(x.to(pluss::ScalarType::Float32).flatten().items<float>(), " ");
}

// The shape as text, e.g. [3, 64, 64].
std::string shape(const pluss::Series& x) {
  return "[" + pluss::tils::OutputEngine::join(x.sizes(), ", ") + "]";
}

int main() {
  // padding is {left, right, top, bottom}: 1 left, 2 right, 1 above, 0 below.
  const auto image = pluss::make_series({1.0f, 2.0f, 3.0f, 4.0f}).reshape({1, 2, 2});
  const auto out = insight::pad(image, {1, 2, 1, 0});
  std::cout << shape(out) << "\n" << values(out) << "\n";
}
