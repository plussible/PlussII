#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({6.0, 7.5, 9.0}));
  const auto shorter = Stream(pluss::make_series({1.0, 2.0}));
  try {
    std::cout << data.mul(shorter).to_string() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "mul: " << e.message() << "\n";
  }
  return 0;
}
