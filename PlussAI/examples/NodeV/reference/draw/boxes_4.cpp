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
  const auto canvas = pluss::series::zeros({1, 10, 14}, pluss::ScalarType::UInt8);
  attempt([&] { (void)insight::draw::boxes(canvas, pluss::make_series({1.0f, 2.0f, 3.0f}).reshape({1, 3})); });
  attempt([&] { (void)insight::draw::boxes(canvas, pluss::make_series({8.0f, 1.0f, 2.0f, 9.0f}).reshape({1, 4})); });
}
