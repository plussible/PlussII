#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}));
  const auto price = data.name("price");
  const auto bare = price.unname();
  std::cout << std::boolalpha << price.named() << " " << bare.named() << "\n";
  return 0;
}
