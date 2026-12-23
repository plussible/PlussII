#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({1.0, 2.0, 3.0, 4.0, 5.0}), pluss::make_series({true, true, false, true, true}));
  std::cout << data.ts().rolling_block({2}) << "\n";
  return 0;
}
