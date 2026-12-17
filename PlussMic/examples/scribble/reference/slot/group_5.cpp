#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto sales = Slot::mix({5.0, "n/a", 2.0, 4.0});
  const auto shop = Slot(pluss::make_note({"east", "west", "east", "west"}));
  std::cout << sales.group(pluss::table::ShelfGroupOptions{}, pluss::scribble::Policy::series_only).by(shop).sum() << "\n";
  return 0;
}
