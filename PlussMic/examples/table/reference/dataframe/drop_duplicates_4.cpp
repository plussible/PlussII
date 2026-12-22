#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto orders = DataFrame({
      {"order_id", Shelf(pluss::make_series({101, 102, 103, 104, 105, 106}))},
      {"city",     Shelf(pluss::make_note({"Accra", "Accra", "Tema", "Accra", "Kumasi", "Tema"}))},
      {"product",  Shelf(pluss::make_note({"Laptop", "Laptop", "Phone", "Laptop", "Laptop", "Phone"}))},
  });
  DataFrame bad;
  try {
    auto unique_combos_last = bad.drop_duplicates({"city", "product"}, false, true);
  } catch (const pluss::Error& e) {
    std::cout << "drop_duplicates: " << e.message() << "\n";
  }
  return 0;
}
