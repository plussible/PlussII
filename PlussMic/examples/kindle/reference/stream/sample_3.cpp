#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}));
  std::cout << data.sample(0.6, 3).to_string() << "\n";
  std::cout << data.sample(1.0, 3, true).to_string() << "\n";
  return 0;
}
