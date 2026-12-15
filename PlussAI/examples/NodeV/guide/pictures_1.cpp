#include <pluss/ai/insight.h>
#include <pluss/tils.h>

#include <iostream>
#include <string>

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
  // Make a picture to work with and write it twice: lossless as PNG, lossy as JPEG at quality 90.
  const auto image = scene();
  insight::save("scene.png", image);
  insight::save("scene.jpg", image, 90);

  const auto png = insight::load("scene.png");
  const auto jpg = insight::load("scene.jpg");
  std::cout << shape(png) << " " << png.dtype() << "\n";
  std::cout << "png is identical: " << std::boolalpha << png.equal(image) << "\n";
  std::cout << "jpeg is identical: " << jpg.equal(image) << "\n";

  // A lower quality gives a smaller JPEG file (sizes are counts of bytes) and a less exact picture.
  std::cout << "quality 30 is smaller than quality 90: " << (insight::encode_jpeg(image, 30).size(0) < insight::encode_jpeg(image, 90).size(0)) << "\n";

  // Read the same file with one grey channel.
  std::cout << shape(insight::load("scene.png", insight::ImageReadMode::Gray)) << "\n";
}
