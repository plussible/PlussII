#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto df = DataFrame({
      {"order_id", Shelf(pluss::make_series({101, 102, 103}))},
      {"sales",    Shelf(pluss::make_series({100.0, 120.0, 90.0}))},
      {"city",     Shelf(pluss::make_note({"Accra", "Tema", "Kumasi"}))},
  });

  auto out = df.rename({{"sales", "revenue"}, {"city", "location"}});
  std::cout << out; std::cout << "\n";
  return 0;
}
