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
  attempt([] { (void)insight::resize(numbers(), {0, 3}); });
  attempt([] { (void)insight::resize(numbers(), 0); });
  attempt([] { (void)insight::resize(numbers(), 8, {}, 4); });
  attempt([] { (void)insight::resize(pluss::make_series({1.0f, 2.0f}), {1, 1}); });
}
