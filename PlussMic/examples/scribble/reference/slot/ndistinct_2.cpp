#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_series({3.0, 1.0, 4.0}), pluss::make_series({true, false, true}));
  std::cout << data.ndistinct().to_int() << "\n";
  pluss::kindle::DistinctOptions options;
  options.dropnull = false;
  std::cout << data.ndistinct(options).to_int() << "\n";
  return 0;
}
