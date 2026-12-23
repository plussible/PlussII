#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto sales = Shelf(pluss::make_series({100.0, 200.0, 150.0, 90.0}));
  auto tagged = sales.label().set(
      Shelf(pluss::make_note({"east", "west", "east", "north"})));
  auto in_set = tagged.label().has(Shelf(pluss::make_note({"west", "north"})));
  std::cout << in_set; std::cout << "\n";
  return 0;
}
