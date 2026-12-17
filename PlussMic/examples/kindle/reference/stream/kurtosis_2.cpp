#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}));
  const auto enough = data.kurtosis(5);
  const auto short_of_values = data.kurtosis(6);
  std::cout << "5 of 5: " << enough.to_dbl() << "\n";
  std::cout << "6 asked: " << (short_of_values.stream().nnull() == 1 ? "NULL" : "a value") << "\n";
  return 0;
}
