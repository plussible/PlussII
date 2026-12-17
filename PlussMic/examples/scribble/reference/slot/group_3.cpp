#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto sales = Slot(pluss::make_series({5.0, 7.0, 2.0}));
  const auto shop = Slot(pluss::make_note({"west", "east", "west"}));
  std::cout << sales.group().by(shop).sum() << "\n";
  pluss::table::ShelfGroupOptions options;
  options.sort = true;
  std::cout << sales.group(options).by(shop).sum() << "\n";
  return 0;
}
