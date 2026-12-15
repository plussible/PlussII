#include <pluss/ai/insight.h>
#include <pluss/tils.h>

#include <iostream>
#include <string>

namespace insight = pluss::ai::insight;

// The values as text, in one line.
std::string values(const pluss::Series& x) {
  return pluss::tils::OutputEngine::join(x.to(pluss::ScalarType::Float32).flatten().items<float>(), " ");
}

int main() {
  // Boxes cut away by a transform have no width: min_size 0 keeps all, anything above drops them.
  const auto gone = insight::ops::clip_boxes(pluss::make_series({30.0f, 30.0f, 40.0f, 40.0f, 1.0f, 1.0f, 5.0f, 5.0f}).reshape({2, 4}), 20, 20);
  std::cout << values(insight::ops::keep_large(gone, 0.0)) << " | " << values(insight::ops::keep_large(gone, 1.0)) << "\n";
}
