#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto orders = DataFrame({
      {"order_id", Shelf(pluss::make_series({101, 102, 103, 104, 105, 106}))},
      {"city",     Shelf(pluss::make_note({"Accra", "Accra", "Tema", "Tema", "Kumasi", "Kumasi"}))},
      {"product",  Shelf(pluss::make_note({"Laptop", "Headphones", "Laptop", "Monitor", "Headphones", "Monitor"}))},
      {"sales",    Shelf(pluss::make_series({100.0, 120.0, 90.0, 150.0, 80.0, 60.0}))},
  });

  auto by_city_product = orders.pivot("city", "product", "sales");
  std::cout << by_city_product; std::cout << "\n";
  return 0;
}
