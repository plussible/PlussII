#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({0.0, 1.0, 2.0}));
  std::cout << data.exp().to_string() << "\n";
  return 0;
}
