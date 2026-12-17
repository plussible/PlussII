#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto counts = Stream(pluss::make_series(std::vector<std::int64_t>{3, 1, 4}, {3}));
  const auto flags = Stream(pluss::make_series({true, false, true}));
  std::cout << "integers: " << counts.median().to_dbl() << "\n";
  std::cout << "true and false: " << flags.median().to_dbl() << "\n";
  return 0;
}
