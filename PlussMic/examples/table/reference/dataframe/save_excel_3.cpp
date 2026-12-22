#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto orders = DataFrame({
      {"id",    Shelf(pluss::make_series({101, 102, 103}))},
      {"city",  Shelf(pluss::make_note({"Accra", "Tema", "Kumasi"}))},
      {"units", Shelf(pluss::make_series({2, 1, 4}))},
  });
  pluss::loader::WriteExcelOptions options;
  options.sheet_name = "Regions";
  options.add_cases = true;

  orders.save_excel("orders_options.xlsx", options);
  std::cout << orders << "\n";
  return 0;
}
