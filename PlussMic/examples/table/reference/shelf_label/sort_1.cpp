#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto tagged = Shelf(pluss::make_series({100.0, 200.0, 150.0, 90.0}))
                    .label().set(Shelf(pluss::make_note({"east", "west", "east", "north"})));
  std::cout << tagged; std::cout << "\n";

  auto ascending = tagged.label().sort();
  std::cout << ascending; std::cout << "\n";

  auto descending = tagged.label().sort(false);
  std::cout << descending; std::cout << "\n";
  return 0;
}
