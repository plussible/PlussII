#include <pluss/ai/insight.h>
#include <pluss/tils.h>

#include <iostream>
#include <string>

namespace insight = pluss::ai::insight;

// The values as text, in one line.
std::string values(const pluss::Series& x) { return pluss::tils::OutputEngine::join(x.to(pluss::ScalarType::Float32).flatten().items<float>(), " "); }

int main() {
  // What a detector reports for the picture: the red square found three times, and a patch of ground found once.
  const auto raw = pluss::make_series({24.0f, 16.0f, 44.0f, 32.0f,
                                        25.0f, 17.0f, 45.0f, 33.0f,
                                        22.0f, 14.0f, 42.0f, 30.0f,
                                         2.0f,  2.0f, 12.0f, 10.0f}).reshape({4, 4});
  const auto scores = pluss::make_series({0.95f, 0.90f, 0.60f, 0.40f});
  // How much the boxes overlap each other: the first three are one object.
  const auto overlap = insight::ops::box_iou(raw, raw);
  std::cout << values(overlap.select(0, 0)) << "\n";

  // Keep the best box of each group: with 0.5 the three become one, the patch stays.
  std::cout << "kept " << values(insight::ops::nms(raw, scores, 0.5)) << "\n";

  // Clean what a detector may produce: cut to the picture, then drop boxes that are too small.
  const auto tidy = insight::ops::clip_boxes(raw, 48, 64);
  std::cout << "large enough " << values(insight::ops::keep_large(tidy, 11.0)) << "\n";
}
