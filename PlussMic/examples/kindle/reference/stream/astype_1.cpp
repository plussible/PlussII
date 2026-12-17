#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::series::arange(0, 3, pluss::ScalarType::Int64));
  std::cout << data.astype(pluss::ScalarType::Float64).to_string() << "\n";
  return 0;
}
