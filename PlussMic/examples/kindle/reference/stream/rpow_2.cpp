#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({2.0, 3.0, 4.0}));
  const auto other = Stream(pluss::make_series({2.0, 1.0, 0.5}));
  std::cout << data.rpow(other).to_string() << "\n";
  return 0;
}
