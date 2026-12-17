#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto two = Stream(pluss::make_series({2.0, 3.0}));
  const auto flat = Stream(pluss::make_series({2.0, 2.0, 2.0, 2.0}));
  const auto result = two.kurtosis();
  std::cout << "two values: " << (result.stream().nnull() == 1 ? "NULL" : "a value") << "\n";
  std::cout << "equal values: " << flat.kurtosis().to_dbl() << "\n";
  return 0;
}
