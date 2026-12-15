#include <pluss/ai/insight.h>

#include <iostream>

namespace insight = pluss::ai::insight;

int main() {
  // Two true objects, a cat (class 1) and a dog (class 2).
  const insight::ops::Objects truth{pluss::make_series({0.0f, 0.0f, 10.0f, 10.0f, 20.0f, 20.0f, 30.0f, 30.0f}).reshape({2, 4}), pluss::make_series({1, 2}).to(pluss::ScalarType::Int64), {}};
  // per_class: class 0 has no true object (-1); classes 1 and 2 are scored.
  insight::DetectionMetric metric;
  const auto boxes = pluss::make_series({0.0f, 0.0f, 10.0f, 10.0f, 50.0f, 50.0f, 60.0f, 60.0f}).reshape({2, 4});
  metric.add({boxes, truth.labels, pluss::make_series({0.9f, 0.8f})}, truth);
  for (const double each : metric.compute().per_class) std::cout << each << "\n";
}
