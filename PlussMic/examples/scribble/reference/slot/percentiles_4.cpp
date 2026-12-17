#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto counts = Slot(pluss::make_series(std::vector<std::int64_t>{3, 1, 4}, {3}));
  std::cout << counts.percentiles({0.5, 0.75});
  return 0;
}
