#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Axel;
using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Axel({
      Registry({{"score", Slot(pluss::make_series({3.0, 1.0}))}}),
      Registry({{"score", Slot(pluss::make_series({2.0, 7.0}))}}),
  },
      Slot(pluss::make_series(std::vector<std::int64_t>{2024, 2025})));
  std::cout << data.loc(std::int64_t{2025}) << "\n";
  return 0;
}
