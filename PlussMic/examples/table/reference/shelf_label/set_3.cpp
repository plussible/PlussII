#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto sales = Shelf(pluss::make_series({90.0, 150.0, 200.0, 100.0}));
  auto tagged = sales.label().set(
      Shelf(pluss::make_note({"north", "east", "west", "east"})));
  std::cout << tagged; std::cout << "\n";
  return 0;
}
