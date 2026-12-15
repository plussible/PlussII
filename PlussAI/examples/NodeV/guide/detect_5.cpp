#include <pluss/ai/insight.h>
#include <pluss/tils.h>

#include <iostream>
#include <string>

namespace insight = pluss::ai::insight;

// The values as text, in one line.
std::string values(const pluss::Series& x) { return pluss::tils::OutputEngine::join(x.to(pluss::ScalarType::Float32).flatten().items<float>(), " "); }

int main() {
  const auto label = pluss::make_series({1}).to(pluss::ScalarType::Int64);
  const auto boxes = pluss::make_series({0.0f, 0.0f, 10.0f, 10.0f, 1.0f, 1.0f, 11.0f, 11.0f}).reshape({2, 4});
  const auto scores = pluss::make_series({0.9f, 0.8f});

  // nms compares every pair of boxes, whatever their class: a cat next to a dog can remove the dog.
  std::cout << "nms keeps " << values(insight::ops::nms(boxes, scores, 0.5)) << "\n";
  const auto classes = pluss::make_series({0, 1}).to(pluss::ScalarType::Int64);
  std::cout << "batched_nms keeps " << values(insight::ops::batched_nms(boxes, scores, classes, 0.5)) << "\n";

  // Boxes of a mask are the first and last set pixel, so a box of one pixel is 3 2 3 2, not 3 2 4 3.
  const auto single = (pluss::series::arange(0, 48, pluss::Config{}.with_dtype(pluss::ScalarType::Float32)).reshape({1, 6, 8}).eq(19.0));
  std::cout << "mask box " << values(insight::ops::mask_boxes(single)) << "\n";

  // The metric needs scores for what was found: without them it refuses.
  insight::DetectionMetric metric;
  try {
    metric.add({boxes, classes, {}}, {boxes, classes, {}});
  } catch (const pluss::Error& e) {
    std::cout << e.message() << "\n";
  }
}
