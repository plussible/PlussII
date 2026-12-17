#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto flags = Stream(pluss::make_series({true, false, true}));
  std::cout << flags.mode().to_string() << "\n";
  return 0;
}
