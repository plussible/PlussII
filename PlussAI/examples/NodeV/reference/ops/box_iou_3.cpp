#include <pluss/ai/insight.h>
#include <pluss/tils.h>

#include <iostream>
#include <string>
#include <utility>
#include <vector>

namespace insight = pluss::ai::insight;

// Three boxes as [3, 4] corners (x1, y1, x2, y2): A and B overlap a lot, C is far away.
pluss::Series boxes3() {
  return pluss::make_series({0.0f, 0.0f, 10.0f, 10.0f, 1.0f, 1.0f, 11.0f, 11.0f, 20.0f, 20.0f, 30.0f, 30.0f}).reshape({3, 4});
}

// The values as text, in one line.
std::string values(const pluss::Series& x) {
  return pluss::tils::OutputEngine::join(x.to(pluss::ScalarType::Float32).flatten().items<float>(), " ");
}

int main() {
  // The three other measures for the same boxes; each differs most for boxes that do not touch.
  using insight::ops::Overlap;
  for (const auto& [name, kind] : std::vector<std::pair<std::string, Overlap>>{{"Plain", Overlap::Plain}, {"Generalized", Overlap::Generalized}, {"Distance", Overlap::Distance}, {"Complete", Overlap::Complete}}) {
    std::cout << name << ": A with C " << values(insight::ops::box_iou(boxes3().slice(0, 0, 1), boxes3().slice(0, 2, 3), kind)) << "\n";
  }
}
