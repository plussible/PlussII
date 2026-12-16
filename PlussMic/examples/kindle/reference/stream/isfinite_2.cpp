#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({1.0, 2.5, -3.0}));
  std::cout << data.isfinite().to_string() << "\n";
  return 0;
}
