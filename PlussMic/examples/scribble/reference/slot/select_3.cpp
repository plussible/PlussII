#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto yes = pluss::table::Shelf(pluss::make_series({true, true}));
  const auto a = Slot(pluss::make_series({1.0, 2.0}));
  const auto b = Slot(pluss::make_series({10.0, 20.0}));
  std::cout << Slot::select({yes, yes}, {a, b}, b) << "\n";
  return 0;
}
