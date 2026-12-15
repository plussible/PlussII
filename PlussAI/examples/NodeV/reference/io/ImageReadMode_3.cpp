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

// The shape as text, e.g. [3, 64, 64].
std::string shape(const pluss::Series& x) {
  return "[" + pluss::tils::OutputEngine::join(x.sizes(), ", ") + "]";
}

int main() {
  // Alpha is added fully opaque when the file has none.
  const auto rgba = insight::decode(insight::encode_png(picture()), insight::ImageReadMode::Rgba);
  std::cout << "alpha lowest " << values(rgba.select(0, 3).min()) << ", highest " << values(rgba.select(0, 3).max()) << "\n";
  const auto grey_alpha = insight::decode(insight::encode_png(picture()), insight::ImageReadMode::GrayAlpha);
  std::cout << "grey+alpha " << shape(grey_alpha) << "\n";
}
