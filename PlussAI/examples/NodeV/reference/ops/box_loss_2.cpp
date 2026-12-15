#include <pluss/ai/insight.h>
#include <pluss/tils.h>

#include <iostream>
#include <string>
#include <utility>
#include <vector>

namespace insight = pluss::ai::insight;

// The values as text, in one line.
std::string values(const pluss::Series& x) {
  return pluss::tils::OutputEngine::join(x.to(pluss::ScalarType::Float32).flatten().items<float>(), " ");
}

int main() {
  // The three kinds on a prediction that does not touch its target.
  const auto predicted = pluss::make_series({0.0f, 0.0f, 10.0f, 10.0f}).reshape({1, 4});
  const auto target = pluss::make_series({20.0f, 20.0f, 30.0f, 30.0f}).reshape({1, 4});
  using insight::ops::Overlap;
  for (const auto& [name, kind] : std::vector<std::pair<std::string, Overlap>>{{"Generalized", Overlap::Generalized}, {"Distance", Overlap::Distance}, {"Complete", Overlap::Complete}}) {
    std::cout << name << " " << values(insight::ops::box_loss(predicted, target, kind)) << "\n";
  }
}
