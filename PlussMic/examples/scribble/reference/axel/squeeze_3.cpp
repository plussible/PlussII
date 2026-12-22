#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Axel;
using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Axel({
      Registry({{"score", Slot(pluss::make_series({3.0, 1.0, 4.0}))}}),
  });
  std::cout << std::boolalpha << (data.squeeze().tracks() == data.registry(0).tracks()) << "\n";
  return 0;
}
