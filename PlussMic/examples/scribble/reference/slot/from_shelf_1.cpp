#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const pluss::table::Shelf shelf(pluss::make_series({1.0, 2.0}));
  std::cout << Slot::from_shelf(shelf) << "\n";
  return 0;
}
