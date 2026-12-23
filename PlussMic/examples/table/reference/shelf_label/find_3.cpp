#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto tagged = Shelf(pluss::make_series({90.0, 150.0, 200.0, 100.0}))
                    .label().set(Shelf(pluss::make_note({"north", "east", "west", "east"})));

  auto targets = Shelf(pluss::make_note({"south", "north", "west"}));
  auto out = tagged.label().find(targets);
  std::cout << out; std::cout << "\n";
  return 0;
}
