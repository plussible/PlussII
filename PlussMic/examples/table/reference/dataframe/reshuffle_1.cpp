#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto orders = DataFrame({
      {"id",    Shelf(pluss::make_series({1, 2, 3}))},
      {"sales", Shelf(pluss::make_series({100.0, 120.0, 90.0}))},
      {"city",  Shelf(pluss::make_note({"Accra", "Tema", "Kumasi"}))},
  });
  std::cout << orders; std::cout << "\n";
  auto reshuffled = orders.reshuffle(Axis::Case, 42);
  std::cout << reshuffled.ncases() << "\n";
  std::cout << reshuffled.arrange({"id"}).equals(orders) << "\n";
  return 0;
}
