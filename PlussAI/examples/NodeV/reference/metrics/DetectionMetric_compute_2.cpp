#include <pluss/ai/insight.h>

#include <iostream>

namespace insight = pluss::ai::insight;

int main() {
  // Two true objects, a cat (class 1) and a dog (class 2).
  const insight::ops::Objects truth{pluss::make_series({0.0f, 0.0f, 10.0f, 10.0f, 20.0f, 20.0f, 30.0f, 30.0f}).reshape({2, 4}), pluss::make_series({1, 2}).to(pluss::ScalarType::Int64), {}};
  // per_class has an entry for each class number up to the largest seen; -1 where no true object has that class (here class 0).
  insight::DetectionMetric metric;
  const auto boxes = pluss::make_series({0.0f, 0.0f, 10.0f, 10.0f, 22.0f, 22.0f, 32.0f, 32.0f}).reshape({2, 4});
  metric.add({boxes, truth.labels, pluss::make_series({0.9f, 0.8f})}, truth);
  for (const double each : metric.compute().per_class) std::cout << each << " ";
  std::cout << "\n";
}
