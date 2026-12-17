#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto tail = Stream(pluss::make_series({1.0, 1.0, 2.0, 2.0, 12.0}));
  const auto even = Stream(pluss::make_series({1.0, 2.0, 3.0, 4.0, 5.0}));
  std::cout << "long tail: " << tail.kurtosis().to_dbl() << "\n";
  std::cout << "symmetric: " << even.kurtosis().to_dbl() << "\n";
  return 0;
}
