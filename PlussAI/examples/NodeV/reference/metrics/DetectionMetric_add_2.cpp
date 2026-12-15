#include <pluss/ai/insight.h>

#include <iostream>

namespace insight = pluss::ai::insight;

int main() {
  // Two true objects, a cat (class 1) and a dog (class 2).
  const insight::ops::Objects truth{pluss::make_series({0.0f, 0.0f, 10.0f, 10.0f, 20.0f, 20.0f, 30.0f, 30.0f}).reshape({2, 4}), pluss::make_series({1, 2}).to(pluss::ScalarType::Int64), {}};
  // The higher score is tried first. Here a box that is slightly off scores higher than the exact one, which costs at the stricter thresholds, so map is below map50.
  insight::DetectionMetric metric;
  const auto boxes = pluss::make_series({21.0f, 21.0f, 31.0f, 31.0f, 20.0f, 20.0f, 30.0f, 30.0f}).reshape({2, 4});
  const auto labels = pluss::make_series({2, 2}).to(pluss::ScalarType::Int64);
  metric.add({boxes, labels, pluss::make_series({0.9f, 0.3f})}, {truth.boxes.slice(0, 1, 2), pluss::make_series({2}).to(pluss::ScalarType::Int64), {}});
  const auto result = metric.compute();
  std::cout << result.map50 << " " << result.map << "\n";
}
