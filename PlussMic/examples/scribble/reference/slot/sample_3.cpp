#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}));
  std::cout << data.sample(0.6, 3) << "\n";
  std::cout << data.sample(1.0, 3, true) << "\n";
  return 0;
}
