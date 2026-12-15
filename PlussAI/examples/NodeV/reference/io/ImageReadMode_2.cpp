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
  // Gray is the weighted sum of red, green and blue; a grey file is left as it is.
  const auto colour = insight::encode_png(picture());
  const auto grey = insight::decode(colour, insight::ImageReadMode::Gray);
  std::cout << "colour pixel " << values(picture().select(1, 0).select(1, 5)) << "\n";
  std::cout << "gray pixel   " << values(grey.select(1, 0).select(1, 5)) << "\n";
}
