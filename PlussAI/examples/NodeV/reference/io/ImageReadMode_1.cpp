#include <pluss/ai/insight.h>
#include <pluss/tils.h>

#include <iostream>
#include <string>
#include <utility>
#include <vector>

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
  // The channels each mode gives for a colour file and for a grey one.
  const auto colour = insight::encode_png(picture());
  const auto grey = insight::encode_png(picture().slice(0, 0, 1));
  const std::vector<std::pair<std::string, insight::ImageReadMode>> modes{
      {"Unchanged", insight::ImageReadMode::Unchanged}, {"Gray", insight::ImageReadMode::Gray},
      {"GrayAlpha", insight::ImageReadMode::GrayAlpha}, {"Rgb", insight::ImageReadMode::Rgb},
      {"Rgba", insight::ImageReadMode::Rgba}};
  for (const auto& [name, mode] : modes) {
    std::cout << name << ": colour file " << shape(insight::decode(colour, mode)) << ", grey file "
              << shape(insight::decode(grey, mode)) << "\n";
  }
}
