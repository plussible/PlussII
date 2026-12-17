#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}));
  std::cout << "se: " << data.se().to_dbl() << "\n";
  std::cout << "std: " << data.std().to_dbl() << "\n";
  return 0;
}
