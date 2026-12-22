#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto orders = DataFrame({
      {"id",    Shelf(pluss::make_series({1, 2, 3}))},
      {"sales", Shelf(pluss::make_series({100.0, 120.0, 90.0}))},
      {"city",  Shelf(pluss::make_note({"Accra", "Tema", "Kumasi"}))},
  });
  std::cout << orders; std::cout << "\n";
  auto shifted_sales_only = orders.features({"sales"}).shift(2);
  std::cout << shifted_sales_only; std::cout << "\n";

  auto shifted_sales = orders.update(shifted_sales_only);
  std::cout << shifted_sales; std::cout << "\n";
  return 0;
}
