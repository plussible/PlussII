#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto values = Shelf(pluss::make_series({10.0, 20.0, 30.0, 40.0, 50.0}));
  auto region = Shelf(pluss::make_note({"east", "west", "east", "west", "east"}));
  auto tier = Shelf(pluss::make_note({"a", "a", "b", "b", "a"}));

  std::cout << values.group().by({region, tier}).median();
  return 0;
}
