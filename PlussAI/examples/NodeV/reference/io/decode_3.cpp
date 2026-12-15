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

// The shape as text, e.g. [3, 64, 64].
std::string shape(const pluss::Series& x) {
  return "[" + pluss::tils::OutputEngine::join(x.sizes(), ", ") + "]";
}

int main() {
  // Modes choose the channels. A colour file read as Gray has one channel, as Rgba four.
  const auto bytes = insight::encode_png(picture());
  std::cout << "Unchanged " << shape(insight::decode(bytes)) << "\n";
  std::cout << "Gray      " << shape(insight::decode(bytes, insight::ImageReadMode::Gray)) << "\n";
  std::cout << "Rgba      " << shape(insight::decode(bytes, insight::ImageReadMode::Rgba)) << "\n";
}
