#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  ShelfGroupOptions options;
  options.sort = true;

  auto values = Shelf(pluss::make_series({10.0, 20.0, 30.0, 40.0, 50.0}));
  auto key = Shelf(pluss::make_note({"b", "a", "b", "a", "b"}));

  std::cout << values.group(options).by(key).median();
  return 0;
}
