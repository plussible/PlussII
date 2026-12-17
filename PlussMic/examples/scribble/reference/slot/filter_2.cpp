#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}));
  const auto keep = pluss::table::Shelf(pluss::make_series({false, true, true, false, false}));
  std::cout << data.filter(keep) << "\n";
  return 0;
}
