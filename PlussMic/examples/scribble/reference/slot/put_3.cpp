#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_note({"fig", "apple", "pear", "fig", "kiwi"}));
  const auto mask = pluss::table::Shelf(pluss::make_series({true, false, true, false, false}));
  std::cout << data.put(mask, "lime") << "\n";
  return 0;
}
