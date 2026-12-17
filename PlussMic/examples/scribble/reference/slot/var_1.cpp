#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}));
  std::cout << "sample: " << data.var().to_dbl() << "\n";
  std::cout << "population: " << data.var(false).to_dbl() << "\n";
  return 0;
}
