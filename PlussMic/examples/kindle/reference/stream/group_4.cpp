#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto sales = Stream(pluss::make_series({5.0, 7.0, 2.0}));
  const auto shop = Stream(pluss::make_note({"east", "west", "east"}), pluss::make_series({true, false, true}));
  std::cout << sales.group().by(shop).sum().to_string() << "\n";
  pluss::table::ShelfGroupOptions options;
  options.dropnull = false;
  std::cout << sales.group(options).by(shop).sum().to_string() << "\n";
  return 0;
}
