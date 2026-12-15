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
  attempt([] { (void)insight::ops::match_boxes(pluss::make_series({0.5f, 0.2f}), 0.5, 0.4); });
  attempt([] { (void)insight::ops::match_boxes(pluss::make_series({0.5f, 0.2f}).reshape({1, 2}), 0.3, 0.4); });
}
