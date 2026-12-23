#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto tagged = Shelf(pluss::make_series({100.0, 200.0, 150.0, 90.0}))
                    .label().set(Shelf(pluss::make_note({"east", "west", "east", "north"})));
  auto target = Shelf(pluss::make_note({"west", "east", "south"}));
  AlignOptions with_fill;
  with_fill.align = AlignBy::Caselbl;
  with_fill.fill = 0.0;

  auto out3 = tagged.label().align(target, with_fill);
  std::cout << out3; std::cout << "\n";
  return 0;
}
