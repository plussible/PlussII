#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto tagged = Shelf(pluss::make_series({100.0, 200.0, 150.0, 90.0}))
                    .label().set(Shelf(pluss::make_note({"east", "west", "east", "north"})));
  AlignOptions by_label;
  by_label.align = AlignBy::Caselbl;

  auto target = Shelf(pluss::make_note({"west", "east", "south"}));
  auto out2 = tagged.label().align(target, by_label);
  std::cout << out2; std::cout << "\n";
  return 0;
}
