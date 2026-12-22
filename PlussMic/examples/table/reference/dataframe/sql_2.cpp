#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto orders = DataFrame({
      {"id",    Shelf(pluss::make_series({1, 2, 3}))},
      {"sales", Shelf(pluss::make_series({100.0, 120.0, 90.0}))},
      {"city",  Shelf(pluss::make_note({"Accra", "Tema", "Kumasi"}))},
  });
  DataFrame::SqlOptions options;
  options.params["target_city"] = std::string("Tema");

  auto matched = orders.sql(options).execute("SELECT * FROM df WHERE city = {target_city}");
  std::cout << matched; std::cout << "\n";
  return 0;
}
