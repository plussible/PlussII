#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto orders = DataFrame({
      {"id",    Shelf(pluss::make_series({1, 2, 3}))},
      {"sales", Shelf(pluss::make_series({100.0, 120.0, 90.0}))},
      {"city",  Shelf(pluss::make_note({"Accra", "Tema", "Kumasi"}))},
  });
  auto grouped = orders.sql().execute(
      "SELECT city, COUNT(*) AS n, AVG(sales) AS mean_sales "
      "FROM df "
      "GROUP BY city "
      "ORDER BY mean_sales DESC");
  std::cout << grouped; std::cout << "\n";
  return 0;
}
