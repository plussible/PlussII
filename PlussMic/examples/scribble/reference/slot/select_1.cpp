#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto low = pluss::table::Shelf(pluss::make_series({true, false, false, false}));
  const auto high = pluss::table::Shelf(pluss::make_series({false, false, false, true}));
  const auto small = Slot(pluss::make_note({"small", "small", "small", "small"}));
  const auto large = Slot(pluss::make_note({"large", "large", "large", "large"}));
  const auto other = Slot(pluss::make_note({"mid", "mid", "mid", "mid"}));
  std::cout << Slot::select({low, high}, {small, large}, other) << "\n";
  return 0;
}
