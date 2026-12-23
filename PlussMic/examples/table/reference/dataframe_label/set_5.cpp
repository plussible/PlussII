#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto orders = DataFrame(
      {{"region", Shelf(pluss::make_note({"east", "west", "east", "north"}))},
       {"sales",  Shelf(pluss::make_series({100.0, 200.0, 150.0, 90.0}))}});
  auto tagged = orders.labels().set(Shelf(pluss::make_note({"r1", "r2", "r3", "r4"})));
  std::cout << tagged; std::cout << "\n";
  return 0;
}
