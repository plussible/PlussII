#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto tagged = Shelf(pluss::make_series({150.0, 200.0, 100.0}))
                    .label().set(Shelf(pluss::make_note({"c", "b", "a"})));
  std::cout << tagged; std::cout << "\n";

  auto ranged = tagged.label().range();
  std::cout << ranged; std::cout << "\n";
  std::cout << ranged.label().has();
  return 0;
}
