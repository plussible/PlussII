#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}));
  const auto price = data.name("price");
  const auto bare = price.unname();
  std::cout << std::boolalpha << price.named() << " " << bare.named() << "\n";
  return 0;
}
