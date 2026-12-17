#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({1.0, 1.0}));
  std::cout << std::boolalpha << data.unique() << " " << data.ndistinct().to_int() << "\n";
  return 0;
}
