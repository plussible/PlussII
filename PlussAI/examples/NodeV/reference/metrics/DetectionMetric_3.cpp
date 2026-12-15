#include <pluss/ai/insight.h>

#include <iostream>

namespace insight = pluss::ai::insight;

int main() {
  // Two true objects, a cat (class 1) and a dog (class 2).
  const insight::ops::Objects truth{pluss::make_series({0.0f, 0.0f, 10.0f, 10.0f, 20.0f, 20.0f, 30.0f, 30.0f}).reshape({2, 4}), pluss::make_series({1, 2}).to(pluss::ScalarType::Int64), {}};
  // Several pictures are added one at a time; the second has nothing in it and the detector reports nothing.
  insight::DetectionMetric metric;
  metric.add({truth.boxes, truth.labels, pluss::make_series({0.9f, 0.8f})}, truth);
  const insight::ops::Objects none{pluss::series::zeros({0, 4}, pluss::ScalarType::Float32), pluss::series::zeros({0}, pluss::ScalarType::Int64), pluss::series::zeros({0}, pluss::ScalarType::Float32)};
  metric.add(none, {pluss::series::zeros({0, 4}, pluss::ScalarType::Float32), pluss::series::zeros({0}, pluss::ScalarType::Int64), {}});
  std::cout << metric.compute().map << "\n";
}
