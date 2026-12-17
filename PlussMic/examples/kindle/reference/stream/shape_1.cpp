#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}));
  const auto [rows, columns] = data.shape();
  std::cout << rows << " x " << columns << "\n";
  return 0;
}
