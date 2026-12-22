#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto orders = DataFrame({
      {"id",    Shelf(pluss::make_series({1, 2, 3}))},
      {"sales", Shelf(pluss::make_series({100.0, 120.0, 90.0}))},
      {"city",  Shelf(pluss::make_note({"Accra", "Tema", "Kumasi"}))},
  });
  using Move = DataFrame::ReorderSpec;
  std::vector<Move> plan{
      Move::move({"city", "sales"}).first(),
      Move::move("id").after("sales"),
  };
  auto out = orders.reorder(plan);
  std::cout << out; std::cout << "\n";
  return 0;
}
