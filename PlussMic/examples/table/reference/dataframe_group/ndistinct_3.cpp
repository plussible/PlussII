#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto orders = DataFrame({
      {"city", Shelf(pluss::make_note({"Tema", "Tema", "Accra", "Accra", "Accra"}))},
      {"product", Shelf(pluss::make_note({"Tea", "Tea", "Coffee", "Tea", "Tea"}))},
  });
  std::cout << orders; std::cout << "\n";

  auto out = orders.features({"city", "product"})
                 .group()
                 .by({"city"})
                 .ndistinct();
  std::cout << out; std::cout << "\n";
  return 0;
}
