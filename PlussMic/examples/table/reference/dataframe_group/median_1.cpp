#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto orders = DataFrame({
      {"city", Shelf(pluss::make_note({"Accra", "Accra", "Accra", "Tema", "Tema"}))},
      {"amount", Shelf(pluss::make_series({10.0, 50.0, 20.0, 30.0, 70.0}))},
  });
  std::cout << orders; std::cout << "\n";

  auto out = orders.features({"city", "amount"})
                 .group()
                 .by({"city"})
                 .median();
  std::cout << out; std::cout << "\n";
  return 0;
}
