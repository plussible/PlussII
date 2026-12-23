#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto orders = DataFrame(
      {{"region", Shelf(pluss::make_note({"east", "west", "east", "north"}))},
       {"sales",  Shelf(pluss::make_series({100.0, 200.0, 150.0, 90.0}))}});
  auto labeled = orders.labels().set("region", false);
  auto target2 = Shelf(pluss::make_note({"east", "east", "east"}));
  auto out3 = labeled.labels().align(target2);
  std::cout << out3; std::cout << "\n";
  return 0;
}
