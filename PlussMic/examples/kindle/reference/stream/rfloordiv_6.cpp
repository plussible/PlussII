#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({-7.0, 7.0}));
  std::cout << "rfloordiv(2.0):\n" << data.rfloordiv(2.0).to_string() << "\nrfloordiv(-2.0):\n" << data.rfloordiv(-2.0).to_string() << "\n";
  return 0;
}
