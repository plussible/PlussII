#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto sales = DataFrame({
      {"city", Shelf(pluss::make_note({"Accra", "Accra", "Tema", "Tema"}))},
      {"amount", Shelf(pluss::make_series({100.0, 80.0, 50.0, 40.0}))},
  });
  auto stats = sales.group()
                    .by({"city"})
                    .transform({
                        {"amount_mean", "amount", DataFrame::GroupOp::Mean},
                        {"amount_max", "amount", DataFrame::GroupOp::Max},
                        {"n", "", DataFrame::GroupOp::Count},
                    });
  std::cout << stats; std::cout << "\n";
  return 0;
}
