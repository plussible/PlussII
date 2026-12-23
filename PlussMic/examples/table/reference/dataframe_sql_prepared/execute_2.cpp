#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto orders = DataFrame({
      {"id",    Shelf(pluss::make_series({1, 2, 3}))},
      {"sales", Shelf(pluss::make_series({100.0, 120.0, 90.0}))},
      {"city",  Shelf(pluss::make_note({"Accra", "Tema", "Kumasi"}))},
  });
  auto by_column = orders.sql().prepare("SELECT {@col} FROM df WHERE sales > {m}");

  std::cout << by_column.execute({{"m", 95.0}}, {{"col", "city"}});
  return 0;
}
