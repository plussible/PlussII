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
  // The same box in the three ways of writing it. A box from (10, 20) that is 30 wide and 40 tall:
  const auto corners = pluss::make_series({10.0f, 20.0f, 40.0f, 60.0f}).reshape({1, 4});
  std::cout << "Xyxy   " << values(corners) << "\n";
  std::cout << "Xywh   " << values(insight::ops::box_convert(corners, insight::ops::BoxFormat::Xyxy, insight::ops::BoxFormat::Xywh)) << "\n";
  std::cout << "Cxcywh " << values(insight::ops::box_convert(corners, insight::ops::BoxFormat::Xyxy, insight::ops::BoxFormat::Cxcywh)) << "\n";
}
