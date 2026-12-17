#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({1.0})).name("price");
  std::cout << std::boolalpha << data.has_meta("name") << "\n";
  return 0;
}
