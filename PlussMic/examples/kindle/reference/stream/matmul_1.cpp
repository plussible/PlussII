#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto a = Stream(pluss::make_series({1.0, 2.0, 3.0}));
  const auto b = Stream(pluss::make_series({4.0, 5.0, 6.0}));
  std::cout << a.matmul(b).as_series() << "\n";
  return 0;
}
