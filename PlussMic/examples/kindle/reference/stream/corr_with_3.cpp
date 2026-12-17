#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto x = Stream(pluss::make_series({1.0, 2.0, 3.0, 4.0, 5.0}));
  const auto flat = Stream(pluss::make_series({3.0, 3.0, 3.0, 3.0, 3.0}));
  const auto result = x.corr_with(flat);
  std::cout << "value: " << (result.stream().nnull() == 1 ? "NULL" : "a value") << "\n";
  return 0;
}
