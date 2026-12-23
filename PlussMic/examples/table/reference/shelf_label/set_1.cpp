#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto sales = Shelf(pluss::make_series({100.0, 200.0, 150.0, 90.0}));
  auto tagged = sales.label().set(
      Shelf(pluss::make_note({"east", "west", "east", "north"})));
  std::cout << tagged; std::cout << "\n";
  return 0;
}
