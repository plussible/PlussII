#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({4.0, 4.0, 4.0}));
  const auto low = Stream(pluss::make_series({1.0, 4.0, 5.0}));
  const auto high = Stream(pluss::make_series({4.0, 6.0, 9.0}));
  std::cout << data.between(low, high).to_string() << "\n";
  return 0;
}
