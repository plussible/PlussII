#include <pluss/ai/sonic.h>
#include <pluss/tils.h>

#include <iostream>
#include <string>

namespace sonic = pluss::ai::sonic;

// The values as text, in one line.
std::string values(const pluss::Series& x) {
  return pluss::tils::OutputEngine::join(x.to(pluss::ScalarType::Float32).flatten().items<float>(), " ");
}

int main() {
  // The value used for the hidden part, for example the mean of the features.
  const pluss::Series features = pluss::make_series({1.0f, 2.0f, 3.0f, 4.0f, 5.0f, 6.0f, 7.0f, 8.0f}).reshape({1, 8});
  const double fill = features.mean().item<float>();
  std::cout << values(sonic::mask_time(features, {.max_width = 4, .value = fill, .seed = 2})) << "\n";
}
