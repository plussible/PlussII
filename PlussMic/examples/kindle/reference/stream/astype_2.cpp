#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({1.9, -1.9}));
  std::cout << data.astype(pluss::ScalarType::Int64).to_string() << "\n";
  return 0;
}
