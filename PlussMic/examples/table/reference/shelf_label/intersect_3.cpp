#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto tagged = Shelf(pluss::make_series({90.0, 150.0, 200.0, 100.0}))
                    .label().set(Shelf(pluss::make_note({"north", "east", "west", "east"})));

  auto other = Shelf(pluss::make_note({"north", "south", "west"}));
  auto out = tagged.label().intersect(other);
  std::cout << out; std::cout << "\n";
  return 0;
}
