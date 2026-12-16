#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({1.0, -999.0, 3.0, -999.0}));
  std::cout << data.replace(-999.0, pluss::series::null).to_string() << "\n";
  return 0;
}
