#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto sales = Shelf(pluss::make_series({1.0, 2.0, 3.0, 4.0, 5.0}));
  auto key = Shelf(pluss::make_note({"x", "y", "x", "y", "x"}), pluss::make_series({true, true, false, true, true}));

  ShelfGroupOptions options;
  options.dropnull = false;

  std::cout << sales.group(options).by(key).count();
  return 0;
}
