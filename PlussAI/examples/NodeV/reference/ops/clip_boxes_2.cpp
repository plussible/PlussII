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
  // A box entirely outside ends up with no width or height.
  const auto outside = pluss::make_series({30.0f, 30.0f, 40.0f, 40.0f}).reshape({1, 4});
  const auto clipped = insight::ops::clip_boxes(outside, 20, 20);
  std::cout << values(clipped) << ", area " << values(insight::ops::box_area(clipped)) << "\n";
}
