#include <pluss/ai/insight.h>
#include <pluss/tils.h>

#include <iostream>
#include <string>
#include <utility>
#include <vector>

namespace insight = pluss::ai::insight;

// A colour picture of 64 x 64 pixels: red grows to the right, blue downwards, green is half of each.
pluss::Series scene() {
  const auto ramp = pluss::series::arange(0, 64, pluss::Config{}.with_dtype(pluss::ScalarType::Float32)) * 4.0f;
  const auto share = pluss::make_series({1.0f, 0.5f, 0.0f}).reshape({3, 1, 1});
  return (ramp.reshape({1, 1, 64}) * share + ramp.reshape({1, 64, 1}) * (share * -1.0f + 1.0f)).to(pluss::ScalarType::UInt8);
}

// The shape as text, e.g. [3, 64, 64].
std::string shape(const pluss::Series& x) {
  return "[" + pluss::tils::OutputEngine::join(x.sizes(), ", ") + "]";
}

int main() {
  // The five formats, from the same 64 x 64 picture. Lossless ones give the values back.
  const auto image = scene();
  const std::vector<std::pair<std::string, pluss::Series>> files{
      {"PNG", insight::encode_png(image)}, {"TIFF", insight::encode_tiff(image)},
      {"WebP lossless", insight::encode_webp(image, 75, true)}, {"JPEG", insight::encode_jpeg(image, 90)},
      {"GIF", insight::encode_gif(image)}};
  for (const auto& [name, file] : files) {
    const auto back = insight::decode(file);
    std::cout << name << ": " << shape(back) << ", same values " << back.equal(image) << "\n";
  }
}
