#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto x = Stream(pluss::make_series({1.0}));
  std::cout << "corr: " << x.corr(x) << "\n";
  return 0;
}
