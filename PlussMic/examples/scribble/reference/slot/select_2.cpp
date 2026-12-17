#include <pluss/pluss.h>

#include <iostream>
#include <vector>

using pluss::scribble::Slot;

int main() {
  const auto low = pluss::table::Shelf(pluss::make_series({true, false, false, false}));
  const auto high = pluss::table::Shelf(pluss::make_series({false, false, false, true}));
  const auto small = Slot(pluss::make_note({"small", "small", "small", "small"}));
  const auto large = Slot(pluss::make_note({"large", "large", "large", "large"}));
  const auto other = Slot(pluss::make_note({"mid", "mid", "mid", "mid"}));
  const std::vector<pluss::table::Shelf> conditions{low, high};
  const std::vector<Slot> choices{small, large};
  std::cout << Slot::select(conditions, choices, other) << "\n";
  return 0;
}
