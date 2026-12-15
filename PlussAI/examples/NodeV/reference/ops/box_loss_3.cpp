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
  // A loss to train on: it falls as the prediction moves onto its target.
  const auto target = pluss::make_series({0.0f, 0.0f, 10.0f, 10.0f}).reshape({1, 4});
  for (const float shift : {20.0f, 10.0f, 5.0f, 0.0f}) {
    const auto predicted = pluss::make_series({shift, 0.0f, shift + 10.0f, 10.0f}).reshape({1, 4});
    std::cout << "shift " << shift << ": " << values(insight::ops::box_loss(predicted, target)) << "\n";
  }
}
