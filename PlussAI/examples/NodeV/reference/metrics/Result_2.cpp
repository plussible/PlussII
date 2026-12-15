#include <pluss/ai/insight.h>

#include <iostream>

namespace insight = pluss::ai::insight;

int main() {
  // Two true objects, a cat (class 1) and a dog (class 2).
  const insight::ops::Objects truth{pluss::make_series({0.0f, 0.0f, 10.0f, 10.0f, 20.0f, 20.0f, 30.0f, 30.0f}).reshape({2, 4}), pluss::make_series({1, 2}).to(pluss::ScalarType::Int64), {}};
  // A box that overlaps its object by about 0.68 is right at the threshold 0.5 and wrong at 0.75, so map50 is above map75.
  insight::DetectionMetric metric;
  const auto boxes = pluss::make_series({1.0f, 1.0f, 11.0f, 11.0f, 21.0f, 21.0f, 31.0f, 31.0f}).reshape({2, 4});
  metric.add({boxes, truth.labels, pluss::make_series({0.9f, 0.8f})}, truth);
  const auto result = metric.compute();
  std::cout << result.map50 << " " << result.map75 << " " << result.map << "\n";
}
