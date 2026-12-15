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
  attempt([] { (void)insight::ops::grid_anchors(1, 1, 16.0, {}, {1.0}); });
  attempt([] { (void)insight::ops::grid_anchors(1, 1, 16.0, {16.0}, {0.0}); });
}
