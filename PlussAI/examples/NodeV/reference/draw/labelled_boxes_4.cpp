#include <pluss/ai/insight.h>

#include <iostream>

namespace insight = pluss::ai::insight;

int main() {
  const auto attempt = [](const auto& call) {
    try {
      call();
    } catch (const pluss::Error& e) {
      std::cout << e.message() << "\n";
    }
  };
  const auto canvas = pluss::series::zeros({1, 24, 40}, pluss::ScalarType::UInt8);
  const auto boxes = pluss::make_series({4.0f, 12.0f, 36.0f, 22.0f}).reshape({1, 4});
  attempt([&] { (void)insight::draw::labelled_boxes(canvas, boxes, {"cat", "dog"}); });
  attempt([&] { (void)insight::draw::labelled_boxes(canvas, boxes, {"cat"}, {.width = 2}, 0); });
}
