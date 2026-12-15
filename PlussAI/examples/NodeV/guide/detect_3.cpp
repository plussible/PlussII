#include <pluss/ai/insight.h>
#include <pluss/tils.h>

#include <cstdint>
#include <iostream>
#include <string>

namespace insight = pluss::ai::insight;

// The shape as text, e.g. [3, 48, 64].
std::string shape(const pluss::Series& x) { return "[" + pluss::tils::OutputEngine::join(x.sizes(), ", ") + "]"; }

// The values as text, in one line.
std::string values(const pluss::Series& x) { return pluss::tils::OutputEngine::join(x.to(pluss::ScalarType::Float32).flatten().items<float>(), " "); }

int main() {
  // Anchors on a 3 x 4 grid of cells 16 pixels apart, one size and one shape: a box around each cell's corner.
  const auto anchors = insight::ops::grid_anchors(3, 4, 16.0, {32.0}, {1.0});
  std::cout << shape(anchors) << "\n";

  // The true box is the red square. Which anchors learn it, and which are background?
  const auto truth = pluss::make_series({24.0f, 16.0f, 44.0f, 32.0f}).reshape({1, 4});
  const auto overlaps = insight::ops::box_iou(truth, anchors);
  const auto chosen = insight::ops::match_boxes(overlaps);
  std::cout << "matched " << values(chosen) << "\n";

  // A detector learns the offsets that turn an anchor into the box; decoding turns them back.
  const auto best = overlaps.flatten().argmax().item<std::int64_t>();
  const auto anchor = anchors.slice(0, best, best + 1);
  const auto offsets = insight::ops::encode_boxes(truth, anchor);
  std::cout << "anchor " << best << ": offsets " << values(offsets) << "\n";
  std::cout << "decoded " << values(insight::ops::decode_boxes(offsets, anchor)) << "\n";
}
