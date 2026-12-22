#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto orders_with_repeat = DataFrame({
      {"order_id", Shelf(pluss::make_series({101, 102, 103}))},
      {"city",     Shelf(pluss::make_note({"Accra", "Accra", "Tema"}))},
      {"product",  Shelf(pluss::make_note({"Laptop", "Laptop", "Laptop"}))},
      {"sales",    Shelf(pluss::make_series({100.0, 200.0, 90.0}))},
  });

  try {
    auto out = orders_with_repeat.pivot("city", "product", "sales");
  } catch (const pluss::Error& e) {
    std::cout << e.message() << "\n";
  }
  return 0;
}
