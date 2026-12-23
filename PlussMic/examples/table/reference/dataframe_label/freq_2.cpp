#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto orders = DataFrame(
      {{"sales", Shelf(pluss::make_series({1.0, 2.0, 3.0, 4.0, 5.0, 6.0}))}},
      Shelf(pluss::make_note({"east", "west", "east", "north", "east", "south"})));
  std::cout << orders; std::cout << "\n";

  auto full = orders.labels().freq();
  std::cout << full; std::cout << "\n";

  auto top2 = orders.labels().freq(2);
  std::cout << top2; std::cout << "\n";
  return 0;
}
