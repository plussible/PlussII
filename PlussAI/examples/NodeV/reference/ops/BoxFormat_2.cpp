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
  // Back again: converting from a format to itself changes nothing.
  const auto centred = pluss::make_series({25.0f, 40.0f, 30.0f, 40.0f}).reshape({1, 4});
  std::cout << values(insight::ops::box_convert(centred, insight::ops::BoxFormat::Cxcywh, insight::ops::BoxFormat::Xyxy)) << "\n";
  std::cout << values(insight::ops::box_convert(centred, insight::ops::BoxFormat::Cxcywh, insight::ops::BoxFormat::Cxcywh)) << "\n";
}
