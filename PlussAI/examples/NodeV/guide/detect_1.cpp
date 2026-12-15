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
  // Draw what the detector found.
  const auto image = scene();
  // What a detector reports for the picture: the red square found three times, and a patch of ground found once.
  const auto raw = pluss::make_series({24.0f, 16.0f, 44.0f, 32.0f,
                                        25.0f, 17.0f, 45.0f, 33.0f,
                                        22.0f, 14.0f, 42.0f, 30.0f,
                                         2.0f,  2.0f, 12.0f, 10.0f}).reshape({4, 4});
  const auto scores = pluss::make_series({0.95f, 0.90f, 0.60f, 0.40f});
  const auto plain = insight::draw::boxes(image, raw, {.color = {255, 255, 0}, .width = 1});
  const auto named = insight::draw::labelled_boxes(image, raw.slice(0, 0, 1), {"square"});
  insight::save("found.png", plain);
  const auto changed = [&](const pluss::Series& drawn) { return drawn.to(pluss::ScalarType::Int32).ne(image.to(pluss::ScalarType::Int32)).sum().item<std::int64_t>(); };
  std::cout << "pixels changed by 4 boxes " << changed(plain) << ", by 1 named box " << changed(named) << "\n";
}
