#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto sales = DataFrame({
      {"city", Shelf(pluss::make_note({"Tema", "Tema", "Accra", "Accra"}))},
      {"amount", Shelf(pluss::make_series({40.0, 50.0, 80.0, 100.0}))},
  });

  auto city_mean = sales.group()
                        .by({"city"})
                        .transform({
                            {"amount_mean", "amount", DataFrame::GroupOp::Mean},
                        });
  std::cout << city_mean; std::cout << "\n";
  return 0;
}
