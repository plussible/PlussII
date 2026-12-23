#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto orders = DataFrame({
      {"id",    Shelf(pluss::make_series({1, 2, 3}))},
      {"sales", Shelf(pluss::make_series({100.0, 120.0, 90.0}))},
      {"city",  Shelf(pluss::make_note({"Accra", "Tema", "Kumasi"}))},
  });

  auto stmt = orders.sql().prepare("SELECT id, sales FROM df WHERE sales > {min_sales}");

  std::cout << stmt.execute({{"min_sales", 95.0}});
  std::cout << stmt.execute({{"min_sales", 110.0}});
  return 0;
}
