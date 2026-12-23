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
  options.params["m"] = 95.0;

  auto stmt = orders.sql(options).prepare("SELECT id FROM df WHERE sales > {m}");

  std::cout << stmt.execute();
  std::cout << stmt.execute({{"m", 110.0}});
  return 0;
}
