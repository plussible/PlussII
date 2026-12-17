#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}));
  std::cout << data.view(3, 99) << "\n";
  std::cout << data.view(2, 2).size() << "\n";
  return 0;
}
