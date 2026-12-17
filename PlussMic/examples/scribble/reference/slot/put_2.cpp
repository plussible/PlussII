#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}));
  const auto mask = pluss::table::Shelf(pluss::make_series({true, false, true, false, false}));
  const auto other = Slot(pluss::make_series({10.0, 20.0, 30.0, 40.0, 50.0}));
  std::cout << data.put(mask, other) << "\n";
  return 0;
}
