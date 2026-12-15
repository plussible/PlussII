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
  attempt([] { (void)insight::draw::text(pluss::series::zeros({1, 10, 20}, pluss::ScalarType::UInt8), "x", {1, 1}, {}, 0); });
}
