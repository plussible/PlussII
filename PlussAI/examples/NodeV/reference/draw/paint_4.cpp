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
  const auto canvas = pluss::series::zeros({1, 4, 6}, pluss::ScalarType::UInt8);
  attempt([&] { (void)insight::draw::paint(canvas, pluss::series::zeros({3, 3}, pluss::ScalarType::Bool)); });
  attempt([&] { (void)insight::draw::paint(canvas, pluss::series::zeros({4, 6}, pluss::ScalarType::UInt8)); });
  attempt([&] { (void)insight::draw::paint(canvas, pluss::series::zeros({4, 6}, pluss::ScalarType::Bool), {.opacity = 2.0}); });
  attempt([&] { (void)insight::draw::paint(canvas, pluss::series::zeros({4, 6}, pluss::ScalarType::Bool), {.color = {1, 2}}); });
}
