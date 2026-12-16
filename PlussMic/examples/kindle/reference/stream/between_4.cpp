#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({1.0, 3.0, 5.0, 7.0}));
  std::cout << data.between(7.0, 3.0, true).to_string() << "\n";
  return 0;
}
