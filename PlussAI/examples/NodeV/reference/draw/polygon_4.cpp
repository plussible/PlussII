#include <pluss/ai/insight.h>

#include <cmath>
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
  attempt([] { (void)insight::draw::polygon(pluss::series::zeros({1, 8, 12}, pluss::ScalarType::UInt8), {{0, 0}, {4, 4}}); });
  attempt([] { (void)insight::draw::polygon(pluss::series::zeros({8, 12}, pluss::ScalarType::UInt8), {{0, 0}, {4, 0}, {4, 4}}); });
  attempt([] { (void)insight::draw::polygon(pluss::series::zeros({1, 8, 12}, pluss::ScalarType::UInt8), {{0, 0}, {4, 0}, {4, std::nan("")}}); });
}
