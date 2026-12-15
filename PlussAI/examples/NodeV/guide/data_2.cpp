#include <pluss/ai/insight.h>
#include <pluss/tils.h>

#include <filesystem>
#include <iostream>
#include <string>
#include <utility>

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
  // Pictures and masks: the mask holds 1 on the red square and 0 elsewhere.
  std::filesystem::create_directories("seg/images");
  std::filesystem::create_directories("seg/masks");
  const auto image = scene();
  const auto mask = image.select(0, 0).eq(255.0).to(pluss::ScalarType::UInt8).unsqueeze(0);
  insight::save("seg/images/1.png", image);
  insight::save("seg/masks/1.png", mask);

  // A transform acts on both: mirroring the picture mirrors its mask.
  const insight::SegmentationFolder folder("seg", {.transform = [](const pluss::Series& picture, const pluss::Series& labels) {
    return std::make_pair(insight::hflip(picture), insight::hflip(labels));
  }});
  const auto sample = folder.get(0);
  std::cout << shape(sample.at(0)) << " " << shape(sample.at(1)) << "\n";

  // Check they still agree: red where the mask says 1.
  const auto red = sample.at(0).select(1, 0).select(0, 0).gt(0.99).to(pluss::ScalarType::Int64);
  std::cout << "mask matches the red square: " << std::boolalpha << red.equal(sample.at(1).select(0, 0)) << "\n";

  // Paint the mask over the picture and save it.
  const auto overlay = insight::draw::masks(insight::to_dtype(sample.at(0).select(0, 0), pluss::ScalarType::UInt8, true), sample.at(1).to(pluss::ScalarType::Bool), 0.5);
  insight::save("overlay.png", overlay);
  std::cout << shape(overlay) << "\n";
}
