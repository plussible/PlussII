#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}));
  std::cout << "sample: " << data.std().to_dbl() << "\n";
  std::cout << "population: " << data.std(false).to_dbl() << "\n";
  return 0;
}
