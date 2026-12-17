#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({1.0}));
  std::cout << std::boolalpha << data.clear_label().has_label() << "\n";
  return 0;
}
