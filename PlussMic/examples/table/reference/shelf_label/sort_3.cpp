#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto tagged = Shelf(pluss::make_series({90.0, 150.0, 200.0, 100.0}))
                    .label().set(Shelf(pluss::make_note({"north", "east", "west", "east"})));
  std::cout << tagged; std::cout << "\n";

  auto ascending = tagged.label().sort();
  std::cout << ascending; std::cout << "\n";

  auto descending = tagged.label().sort(false);
  std::cout << descending; std::cout << "\n";
  return 0;
}
