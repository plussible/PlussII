#include <pluss/ai/insight.h>

#include <iostream>

namespace insight = pluss::ai::insight;

int main() {
  // Two true objects, a cat (class 1) and a dog (class 2).
  const insight::ops::Objects truth{pluss::make_series({0.0f, 0.0f, 10.0f, 10.0f, 20.0f, 20.0f, 30.0f, 30.0f}).reshape({2, 4}), pluss::make_series({1, 2}).to(pluss::ScalarType::Int64), {}};
  // It can be called again after more pictures are added.
  insight::DetectionMetric metric;
  metric.add({truth.boxes, truth.labels, pluss::make_series({0.9f, 0.8f})}, truth);
  std::cout << metric.compute().map << "\n";
  const auto wrong = pluss::make_series({50.0f, 50.0f, 60.0f, 60.0f, 70.0f, 70.0f, 80.0f, 80.0f}).reshape({2, 4});
  metric.add({wrong, truth.labels, pluss::make_series({0.9f, 0.8f})}, truth);
  std::cout << metric.compute().map << "\n";
}
