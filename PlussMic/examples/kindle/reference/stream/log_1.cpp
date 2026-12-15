#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({1.0, 2.718281828459045, 10.0}));
  std::cout << data.log().to_string() << "\n";
  return 0;
}
