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
  DataFrame bad;
  try {
    auto by_city_product = bad.pivot("city", "product", "sales");
  } catch (const pluss::Error& e) {
    std::cout << "pivot: " << e.message() << "\n";
  }
  return 0;
}
