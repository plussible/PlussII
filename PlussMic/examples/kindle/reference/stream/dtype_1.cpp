#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}));
  std::cout << data.dtype() << "\n";
  const auto whole = Stream(pluss::series::arange(0, 3, pluss::ScalarType::Int64));
  std::cout << whole.dtype() << "\n";
  return 0;
}
