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
  auto common = customers.unify("id", orders);
  auto orders_with_names = DataFrame({
      {"id",     Shelf(pluss::make_series({2.0, 3.0, 4.0}))},
      {"name",   Shelf(pluss::make_note({"Ba", "Ch", "Da"}))},
      {"amount", Shelf(pluss::make_series({100.0, 200.0, 300.0}))},
  });

  auto default_suffix = customers.unify("id", orders_with_names);
  std::cout << default_suffix; std::cout << "\n";

  auto custom_suffix = customers.unify("id", orders_with_names, "id", "common", "_o");
  std::cout << custom_suffix; std::cout << "\n";
  return 0;
}
