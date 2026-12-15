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
  const auto row = pluss::make_series({1.0f, 2.0f, 3.0f}).reshape({1, 1, 3});
  attempt([&] { (void)insight::pad(row, {3, 0, 0, 0}, insight::PadMode::Reflect); });
}
