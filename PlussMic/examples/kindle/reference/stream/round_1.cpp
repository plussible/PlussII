#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({1234.5678, 0.4, -0.6}));
  std::cout << data.round().to_string() << "\n";
  return 0;
}
