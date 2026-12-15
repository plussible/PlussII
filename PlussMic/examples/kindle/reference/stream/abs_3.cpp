#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({-1.0, 2.0}));
  const auto magnitudes = data.abs();
  std::cout << "original:\n" << data.to_string() << "\nabs:\n" << magnitudes.to_string() << "\n";
  return 0;
}
