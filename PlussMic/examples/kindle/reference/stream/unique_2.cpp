#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}));
  const Stream second = data;
  std::cout << std::boolalpha << data.unique() << " " << second.unique() << "\n";
  return 0;
}
