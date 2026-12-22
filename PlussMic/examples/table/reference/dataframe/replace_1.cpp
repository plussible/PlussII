#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto orders = DataFrame({
      {"order_id", Shelf(pluss::make_series({101, 102, 103, 104, 105, 106}))},
      {"city",     Shelf(pluss::make_note({"Accra", "Accra", "Tema", "Tema", "Kumasi", "Kumasi"}))},
  });

  auto out = orders.replace("Kumasi", "Kumasi City");
  std::cout << out; std::cout << "\n";
  return 0;
}
