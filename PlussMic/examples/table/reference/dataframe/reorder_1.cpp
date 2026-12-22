#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto orders = DataFrame({
      {"id",    Shelf(pluss::make_series({1, 2, 3}))},
      {"sales", Shelf(pluss::make_series({100.0, 120.0, 90.0}))},
      {"city",  Shelf(pluss::make_note({"Accra", "Tema", "Kumasi"}))},
  });

  auto spec = DataFrame::ReorderSpec::move("sales").after("city");
  auto reordered = orders.reorder(spec);
  std::cout << reordered; std::cout << "\n";
  return 0;
}
