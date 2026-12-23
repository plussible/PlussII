#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto sales = DataFrame({
      {"city", Shelf(pluss::make_note({"Tema", "Tema", "Accra", "Accra"}))},
      {"amount", Shelf(pluss::make_series({40.0, 50.0, 80.0, 100.0}))},
      {"units", Shelf(pluss::make_series({1.0, 3.0, 1.0, 2.0}))},
  });

  auto out = sales.features({"city", "amount", "units"})
                 .group()
                 .by({"city"})
                 .mean();
  std::cout << out; std::cout << "\n";
  return 0;
}
