#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({1.0, 2.0, 3.0, 4.0, 5.0, 6.0}), pluss::make_series({false, true, false, false, true, false}));
  std::cout << data.interp().to_string() << "\n";
  return 0;
}
