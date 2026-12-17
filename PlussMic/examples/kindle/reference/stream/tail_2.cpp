#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}));
  std::cout << data.tail(2).to_string() << "\n";
  std::cout << data.tail(99).size() << "\n";
  return 0;
}
