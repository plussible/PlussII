#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({2.0, 3.0, 4.0}));
  std::cout << data.rpow(2.0).to_string() << "\n";
  return 0;
}
