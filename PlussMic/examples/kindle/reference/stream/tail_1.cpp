#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::series::arange(0, 8, pluss::ScalarType::Int64));
  std::cout << data.tail().to_string() << "\n";
  return 0;
}
