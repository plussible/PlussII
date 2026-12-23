#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto orders = DataFrame({
      {"city", Shelf(pluss::make_note({"Accra", "Accra", "Accra", "Tema"}))},
      {"product", Shelf(pluss::make_note({"Tea", "Tea", "Coffee", "Tea"}))},
      {"amount", Shelf(pluss::make_series({100.0, 80.0, 30.0, 50.0}))},
  });

  auto out = orders.group({.sort = true})
                 .by({"city", "product"})
                 .agg({
                     {"orders", "", DataFrame::GroupOp::Count},
                     {"revenue", "amount", DataFrame::GroupOp::Sum},
                 });
  std::cout << out; std::cout << "\n";
  return 0;
}
