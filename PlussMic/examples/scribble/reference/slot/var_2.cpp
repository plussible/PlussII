#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto gaps = Slot(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}), pluss::make_series({true, false, true, true, false}));
  const auto counts = Slot(pluss::make_series(std::vector<std::int64_t>{3, 1, 4}, {3}));
  std::cout << "with gaps: " << gaps.var().to_dbl() << "\n";
  std::cout << "integers: " << counts.var().to_dbl() << "\n";
  return 0;
}
