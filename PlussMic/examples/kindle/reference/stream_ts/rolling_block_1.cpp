#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({10.0, 20.0, 15.0, 30.0, 25.0}));
  std::cout << data.ts().rolling_block({2, 3}) << "\n";
  return 0;
}
