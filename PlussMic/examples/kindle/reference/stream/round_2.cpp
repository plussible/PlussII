#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({3.14159, 2.71828, 1.41421}));
  std::cout << data.round(2).to_string() << "\n";
  return 0;
}
