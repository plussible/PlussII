#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto customers = DataFrame({
      {"id",   Shelf(pluss::make_series({1.0, 2.0, 3.0}))},
      {"name", Shelf(pluss::make_note({"Ada", "Bola", "Chen"}))},
  });
  auto orders = DataFrame({
      {"id",     Shelf(pluss::make_series({2.0, 3.0, 4.0}))},
      {"amount", Shelf(pluss::make_series({100.0, 200.0, 300.0}))},
  });
  auto keep_right = customers.unify("id", orders, "id", "keep_right");
  std::cout << keep_right; std::cout << "\n";
  return 0;
}
