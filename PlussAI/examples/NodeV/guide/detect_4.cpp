#include <pluss/ai/insight.h>
#include <pluss/tils.h>

#include <iostream>
#include <string>

namespace insight = pluss::ai::insight;

// The values as text, in one line.
std::string values(const pluss::Series& x) { return pluss::tils::OutputEngine::join(x.to(pluss::ScalarType::Float32).flatten().items<float>(), " "); }

int main() {
  // A detector that finds the square exactly, and one that finds it a few pixels off, on two pictures each.
  const auto truth = pluss::make_series({24.0f, 16.0f, 44.0f, 32.0f}).reshape({1, 4});
  const auto label = pluss::make_series({1}).to(pluss::ScalarType::Int64);
  const insight::ops::Objects there{truth, label, {}};
  const auto shifted = pluss::make_series({27.0f, 19.0f, 47.0f, 35.0f}).reshape({1, 4});
  const auto score = pluss::make_series({0.9f});

  for (const bool exact : {true, false}) {
    insight::DetectionMetric metric;
    for (int picture = 0; picture < 2; ++picture) metric.add({exact ? truth : shifted, label, score}, there);
    const auto result = metric.compute();
    std::cout << (exact ? "exact   " : "shifted ") << "map " << result.map << ", map50 " << result.map50 << ", map75 " << result.map75 << "\n";
  }
}
