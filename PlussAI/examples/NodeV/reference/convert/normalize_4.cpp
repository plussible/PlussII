#include <pluss/ai/insight.h>

#include <iostream>

namespace insight = pluss::ai::insight;

// Two pixels of three channels, as [3, 1, 2]: an orange (200, 90, 40) and a blue (30, 20, 230).
pluss::Series pixels() {
  return pluss::make_series({200, 30, 90, 20, 40, 230}).reshape({3, 1, 2}).to(pluss::ScalarType::UInt8);
}

int main() {
  const auto attempt = [](const auto& call) {
    try {
      call();
    } catch (const pluss::Error& e) {
      std::cout << e.message() << "\n";
    }
  };
  const auto image = insight::to_dtype(pixels(), pluss::ScalarType::Float32, true);
  attempt([&] { (void)insight::normalize(pixels(), {0.5}, {0.5}); });
  attempt([&] { (void)insight::normalize(image, {0.5, 0.5}, {0.5, 0.5}); });
  attempt([&] { (void)insight::normalize(image, {0.5}, {0.0}); });
}
