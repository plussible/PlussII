#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto source = DataFrame({
      {"city",  Shelf(pluss::make_note({"Accra", "Tema", "Kumasi"}))},
      {"units", Shelf(pluss::make_series({2, 5, 1}))},
      {"price", Shelf(pluss::make_series({1200.0, 45.5, 1150.0}))},
  });
  source.save_parquet("orders.parquet");

  auto orders = DataFrame::load_parquet("orders.parquet");
  auto narrowed = DataFrame::load_parquet("orders.parquet", {
      {"usefeats", std::vector<std::string>{"city", "units"}},
  });
  std::cout << narrowed; std::cout << "\n";
  return 0;
}
