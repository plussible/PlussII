#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto values = Shelf(pluss::make_series({1.0, 1.0, 2.0, 3.0, 3.0}));
  auto region = Shelf(pluss::make_note({"east", "west", "east", "west", "east"}));

  std::cout << values.group().by(region).ndistinct();
  return 0;
}
