#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto orders = DataFrame(
      {{"region", Shelf(pluss::make_note({"north", "east", "west", "east"}))},
       {"sales",  Shelf(pluss::make_series({90.0, 150.0, 200.0, 100.0}))}});
  auto labeled = orders.labels().set("region");

  auto other = Shelf(pluss::make_note({"north", "south", "west"}));
  auto out = labeled.labels().intersect(other);
  std::cout << out; std::cout << "\n";
  return 0;
}
