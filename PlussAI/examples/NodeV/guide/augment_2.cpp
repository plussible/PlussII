#include <pluss/ai/insight.h>

#include <cstdint>
#include <iostream>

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

int main() {
  // A picture and the box around its red square, changed alike by giving both the same seed.
  const auto image = scene();
  const insight::Boxes box{pluss::make_series({24.0f, 16.0f, 44.0f, 32.0f}).reshape({1, 4}), 48, 64};

  // How much red lies inside the box and outside it: it should stay inside however the picture is changed.
  const auto red_inside = [](const pluss::Series& picture, const insight::Boxes& b) {
    const auto v = b.xyxy.to(pluss::ScalarType::Float32).flatten().items<float>();
    const auto window = picture.select(0, 0).slice(0, static_cast<std::int64_t>(v[1]), static_cast<std::int64_t>(v[3])).slice(1, static_cast<std::int64_t>(v[0]), static_cast<std::int64_t>(v[2]));
    return window.to(pluss::ScalarType::Float32).mean().item<float>();
  };
  const auto whole = [](const pluss::Series& picture) { return picture.select(0, 0).to(pluss::ScalarType::Float32).mean().item<float>(); };

  for (const std::uint64_t seed : {3, 4, 5}) {
    const auto moved = insight::random::affine(image, {.degrees = 15.0, .translate = {0.1, 0.1}, .scale = {0.8, 1.2}}, {}, seed);
    const auto moved_box = insight::random::affine(box, {.degrees = 15.0, .translate = {0.1, 0.1}, .scale = {0.8, 1.2}}, {}, seed);
    std::cout << "seed " << seed << ": the box holds the red square: " << std::boolalpha << (red_inside(moved, moved_box) > 2 * whole(moved)) << "\n";
  }
}
