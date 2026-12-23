#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto orders = DataFrame(
      {{"region", Shelf(pluss::make_note({"west", "north", "east"}))},
       {"sales",  Shelf(pluss::make_series({100.0, 200.0, 150.0}))}});
  auto labeled = orders.labels().set("region");

  std::cout << labeled.labels().monotonic();
  std::cout << labeled.labels().monotonic(false);
  return 0;
}
