#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto gaps = Stream(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}), pluss::make_series({true, false, true, true, false}));
  std::cout << gaps.percentiles({0.5}).to_string() << "\n";
  std::cout << gaps.percentiles({0.5}, 4).to_string() << "\n";
  return 0;
}
