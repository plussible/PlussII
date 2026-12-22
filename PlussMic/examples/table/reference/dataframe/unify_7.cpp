#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto small_customers = DataFrame({
      {"id",   Shelf(pluss::make_series({1.0, 2.0}))},
      {"name", Shelf(pluss::make_note({"Ada", "Bola"}))},
  });
  auto small_orders = DataFrame({
      {"id",     Shelf(pluss::make_series({2.0, 3.0}))},
      {"amount", Shelf(pluss::make_series({100.0, 200.0}))},
  });

  auto crossed = small_customers.unify({}, small_orders, {}, "cross");
  std::cout << crossed; std::cout << "\n";
  return 0;
}
