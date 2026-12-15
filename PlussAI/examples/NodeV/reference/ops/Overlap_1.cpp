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
  // The four measures for two boxes that overlap, and for two that do not touch.
  const auto a = pluss::make_series({0.0f, 0.0f, 10.0f, 10.0f}).reshape({1, 4});
  const auto near = pluss::make_series({5.0f, 5.0f, 15.0f, 15.0f}).reshape({1, 4});
  const auto far = pluss::make_series({20.0f, 20.0f, 30.0f, 30.0f}).reshape({1, 4});
  using insight::ops::Overlap;
  for (const auto& [name, kind] : std::vector<std::pair<std::string, Overlap>>{{"Plain", Overlap::Plain}, {"Generalized", Overlap::Generalized}, {"Distance", Overlap::Distance}, {"Complete", Overlap::Complete}}) {
    std::cout << name << ": overlapping " << values(insight::ops::box_iou(a, near, kind)) << ", apart " << values(insight::ops::box_iou(a, far, kind)) << "\n";
  }
}
