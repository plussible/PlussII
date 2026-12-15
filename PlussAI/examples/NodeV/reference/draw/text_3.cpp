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
  // A letter that is not in the font shows as a question mark; opacity and colour apply as for a shape.
  const auto canvas = pluss::series::full({1, 10, 12}, 50.0, pluss::ScalarType::UInt8);
  const auto out = insight::draw::text(canvas, "~\xc3\xa9", {1, 1}, {.color = {200}, .opacity = 0.5});
  std::cout << "largest value " << values(out.max()) << ", smallest " << values(out.min()) << "\n";
}
