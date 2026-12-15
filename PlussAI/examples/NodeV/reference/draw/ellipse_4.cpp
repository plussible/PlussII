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
  attempt([] { (void)insight::draw::ellipse(pluss::series::zeros({1, 8, 12}, pluss::ScalarType::UInt8), {6.0, 4.0}, 0.0, 3.0); });
}
