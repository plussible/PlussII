#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}));
  std::cout << data.slice(3, 99).to_string() << "\n";
  std::cout << data.slice(2, 2).size() << "\n";
  return 0;
}
