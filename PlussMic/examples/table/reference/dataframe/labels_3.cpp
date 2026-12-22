#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto sales = DataFrame({
      {"id",    Shelf(pluss::make_series({1, 2, 3}))},
      {"units", Shelf(pluss::make_series({10.0, 7.0, 12.0}))},
  }, Shelf(pluss::make_note({"c1", "c2", "c3"})));
  auto labels = sales.labels().values();
  auto customers = DataFrame({
      {"id",   Shelf(pluss::make_series({1, 2, 3}))},
      {"city", Shelf(pluss::make_note({"Tema", "Accra", "Kumasi"}))},
  }, Shelf(pluss::make_note({"c1", "c2", "c3"})));
  auto by_city = customers.labels().set("city", /*drop_feature=*/true);
  auto sorted_by_city = by_city.labels().sort();
  std::cout << sorted_by_city; std::cout << "\n";
  return 0;
}
