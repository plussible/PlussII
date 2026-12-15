#include <pluss/ai/insight.h>

#include <iostream>

namespace insight = pluss::ai::insight;

int main() {
  // Two true objects, a cat (class 1) and a dog (class 2).
  const insight::ops::Objects truth{pluss::make_series({0.0f, 0.0f, 10.0f, 10.0f, 20.0f, 20.0f, 30.0f, 30.0f}).reshape({2, 4}), pluss::make_series({1, 2}).to(pluss::ScalarType::Int64), {}};
  insight::DetectionMetric metric;
  metric.add({truth.boxes, truth.labels, pluss::make_series({0.9f, 0.8f})}, truth);
  const insight::DetectionMetric::Result result = metric.compute();
  std::cout << result.map << " " << result.map50 << " " << result.map75 << " " << result.per_class.size() << "\n";
}
