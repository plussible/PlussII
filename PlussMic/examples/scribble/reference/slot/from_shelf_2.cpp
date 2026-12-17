#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto shelf = pluss::table::Shelf(pluss::make_series({1.0, 2.0}), pluss::make_series({true, false})).name("price");
  std::cout << Slot::from_shelf(shelf) << "\n";
  return 0;
}
