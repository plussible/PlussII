#include <pluss/ai/insight.h>
#include <pluss/tils.h>

#include <iostream>
#include <string>

namespace insight = pluss::ai::insight;

// A small colour picture of 4 x 6 pixels: a ramp in each of three channels.
pluss::Series picture() {
  const auto at = pluss::series::arange(0, 72, pluss::Config{}.with_dtype(pluss::ScalarType::Float32));
  return (at * 3.0f).reshape({3, 4, 6}).to(pluss::ScalarType::UInt8);
}

// The values as text, in one line.
std::string values(const pluss::Series& x) {
  return pluss::tils::OutputEngine::join(x.to(pluss::ScalarType::Float32).flatten().items<float>(), " ");
}

int main() {
  // 16-bit values are stored as they are.
  const auto wide = (picture().to(pluss::ScalarType::UInt16) * 257).to(pluss::ScalarType::UInt16);
  const auto back = insight::decode(insight::encode_png(wide));
  std::cout << "highest " << values(back.max()) << ", same values " << back.equal(wide) << "\n";
}
