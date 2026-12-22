#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto zero = Registry({{"score", Slot(pluss::make_series({0.0, 0.0, 0.0, 0.0}))}, {"visits", Slot(pluss::make_series({0.0, 0.0, 0.0, 0.0}))}});
  const auto one = Registry({{"score", Slot(pluss::make_series({1.0, 1.0, 1.0, 1.0}))}, {"visits", Slot(pluss::make_series({1.0, 1.0, 1.0, 1.0}))}});
  const auto data = Registry({
      {"score", Slot(pluss::make_series({3.0, 1.0, 4.0, 2.0}))},
      {"visits", Slot(pluss::make_series({10.0, 20.0, 30.0, 40.0}))},
  });
  const auto first = pluss::table::Shelf(pluss::make_series({true, false, false, false}));
  const auto second = pluss::table::Shelf(pluss::make_series({true, true, false, false}));
  std::cout << Registry::select({first, second}, {zero, one}, data) << "\n";
  return 0;
}
