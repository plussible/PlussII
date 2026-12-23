#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto sales = DataFrame({
      {"city", Shelf(pluss::make_note({"Accra", "Accra", "Tema", "Tema"}))},
      {"amount", Shelf(pluss::make_series(
          {100.0, 0.0, 50.0, 40.0}), pluss::make_series(std::vector<bool>{true, false, true, true}))},
      {"units", Shelf(pluss::make_series({2.0, 1.0, 3.0, 1.0}))},
  });
  std::cout << sales; std::cout << "\n";

  auto out = sales.features({"city", "amount", "units"})
                 .group()
                 .by({"city"})
                 .count();
  std::cout << out; std::cout << "\n";
  return 0;
}
