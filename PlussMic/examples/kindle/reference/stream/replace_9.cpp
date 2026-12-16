#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({1.0, 2.0, 1.0}));
  std::cout << data.replace(pluss::make_series(1.0), pluss::make_series(7.0)).to_string() << "\n";
  std::cout << data.replace(pluss::make_series(1.0), pluss::series::null).to_string() << "\n";
  std::cout << data.replace(pluss::series::null, pluss::make_series(7.0)).to_string() << "\n";
  return 0;
}
