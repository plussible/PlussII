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
  attempt([] { (void)insight::ops::box_convert(pluss::make_series({1.0f, 2.0f, 3.0f}).reshape({1, 3}), insight::ops::BoxFormat::Xyxy, insight::ops::BoxFormat::Xywh); });
  attempt([] { (void)insight::ops::box_convert(pluss::make_series({1, 2, 3, 4}).reshape({1, 4}).to(pluss::ScalarType::Int32), insight::ops::BoxFormat::Xyxy, insight::ops::BoxFormat::Xywh); });
}
