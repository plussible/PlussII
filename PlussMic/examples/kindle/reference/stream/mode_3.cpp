#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto gaps = Stream(pluss::make_series({1.0, 2.0, 2.0, 0.0, 0.0, 0.0}), pluss::make_series({true, true, true, false, false, false}));
  std::cout << gaps.mode().to_string() << "\n";
  std::cout << gaps.mode(false).to_string() << "\n";
  return 0;
}
