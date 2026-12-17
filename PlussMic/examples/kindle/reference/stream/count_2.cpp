#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto flags = Stream(pluss::make_series({true, false, true}));
  std::cout << "true: " << flags.count().to_int() << "\n";
  std::cout << "false: " << flags.count(false).to_int() << "\n";
  return 0;
}
