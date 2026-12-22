#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto orders = DataFrame({
      {"city", Shelf(pluss::make_note({"Accra", "tema", "Kumasi"}))},
  });
  std::cout << orders.features({"city"}).nt().upper() << "\n";
  return 0;
}
