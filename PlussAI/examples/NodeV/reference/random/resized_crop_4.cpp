#include <pluss/ai/insight.h>

#include <iostream>

namespace insight = pluss::ai::insight;

// A grey picture of 4 x 6 pixels numbered 0 to 23, row by row.
pluss::Series numbers() {
  return pluss::series::arange(0, 24, pluss::Config{}.with_dtype(pluss::ScalarType::Float32)).reshape({1, 4, 6}).to(pluss::ScalarType::UInt8);
}

int main() {
  const auto attempt = [](const auto& call) {
    try {
      call();
    } catch (const pluss::Error& e) {
      std::cout << e.message() << "\n";
    }
  };
  attempt([] { (void)insight::random::resized_crop(numbers(), {0, 6}); });
  attempt([] { (void)insight::random::resized_crop(numbers(), {4, 6}, {.scale = {0.9, 0.1}}); });
  attempt([] { (void)insight::random::resized_crop(numbers(), {4, 6}, {.ratio = {-1.0, 1.0}}); });
}
