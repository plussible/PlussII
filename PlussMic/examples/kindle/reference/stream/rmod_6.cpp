#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({-7.0, 7.0}));
  std::cout << "rmod(2.0):\n" << data.rmod(2.0).to_string() << "\nrmod(-2.0):\n" << data.rmod(-2.0).to_string() << "\n";
  return 0;
}
