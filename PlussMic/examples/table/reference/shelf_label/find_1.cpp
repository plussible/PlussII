#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto tagged = Shelf(pluss::make_series({100.0, 200.0, 150.0, 90.0}))
                    .label().set(Shelf(pluss::make_note({"east", "west", "east", "north"})));

  auto targets = Shelf(pluss::make_note({"west", "north", "south"}));
  auto out = tagged.label().find(targets);
  std::cout << out; std::cout << "\n";
  return 0;
}
