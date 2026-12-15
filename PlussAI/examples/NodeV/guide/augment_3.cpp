#include <pluss/ai/insight.h>
#include <pluss/tils.h>

#include <cstdint>
#include <filesystem>
#include <iostream>
#include <string>
#include <vector>

namespace insight = pluss::ai::insight;

// A colour picture of 48 x 64: a grey gradient with a red square in the middle (columns 24 to 44, rows 16 to 32).
pluss::Series scene() {
  const pluss::Config f32 = pluss::Config{}.with_dtype(pluss::ScalarType::Float32);
  const auto rows = pluss::series::arange(0, 48, f32).reshape({1, 48, 1});
  const auto cols = pluss::series::arange(0, 64, f32).reshape({1, 1, 64});
  const auto ground = ((rows * 2.0f + cols) * 0.6f).expand({3, 48, 64});
  const auto inside = rows.ge(16.0).logical_and(rows.lt(32.0)).logical_and(cols.ge(24.0)).logical_and(cols.lt(44.0)).to(pluss::ScalarType::Float32);
  const auto red = pluss::make_series({255.0f, 0.0f, 0.0f}).reshape({3, 1, 1});
  return (ground * (inside * -1.0f + 1.0f) + red * inside).to(pluss::ScalarType::UInt8);
}

// The shape as text, e.g. [3, 48, 64].
std::string shape(const pluss::Series& x) { return "[" + pluss::tils::OutputEngine::join(x.sizes(), ", ") + "]"; }

int main() {
  // Colour jitter on four copies of a picture, laid side by side to look at them.
  const auto image = scene();
  std::vector<pluss::Series> copies;
  for (const std::uint64_t seed : {1, 2, 3, 4}) copies.push_back(insight::random::color_jitter(image, {.brightness = 0.4, .contrast = 0.4, .saturation = 0.4, .hue = 0.05}, seed));
  const auto batch = pluss::series::pile(copies, 0);
  const auto sheet = insight::draw::grid(batch, 2);
  std::cout << shape(batch) << " -> " << shape(sheet) << "\n";
  insight::save("jittered.png", sheet);
  std::cout << "written: " << std::boolalpha << std::filesystem::exists("jittered.png") << "\n";
}
