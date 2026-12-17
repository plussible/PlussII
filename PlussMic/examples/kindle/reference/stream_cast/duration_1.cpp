#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::series::arange(1, 4, pluss::ScalarType::Int64));
  std::cout << data.cast().duration().to_string() << "\n";
  return 0;
}
