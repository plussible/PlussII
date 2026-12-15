#include <pluss/ai/insight.h>

#include <iostream>

namespace insight = pluss::ai::insight;

int main() {
  // Two true objects, a cat (class 1) and a dog (class 2).
  const insight::ops::Objects truth{pluss::make_series({0.0f, 0.0f, 10.0f, 10.0f, 20.0f, 20.0f, 30.0f, 30.0f}).reshape({2, 4}), pluss::make_series({1, 2}).to(pluss::ScalarType::Int64), {}};
  // It finds the cat exactly, and puts the dog's box so far off that it overlaps less than half.
  insight::DetectionMetric metric;
  const auto boxes = pluss::make_series({0.0f, 0.0f, 10.0f, 10.0f, 22.0f, 22.0f, 32.0f, 32.0f}).reshape({2, 4});
  metric.add({boxes, truth.labels, pluss::make_series({0.9f, 0.8f})}, truth);
  const auto result = metric.compute();
  std::cout << result.map << " " << result.map50 << " " << result.map75 << "\n";
  for (const double each : result.per_class) std::cout << each << " ";
  std::cout << "\n";
}
