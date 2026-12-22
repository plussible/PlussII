#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto orders = DataFrame({
      {"id",    Shelf(pluss::make_series({1, 2, 3}))},
      {"city",  Shelf(pluss::make_note({"Accra", "Tema", "Kumasi"}))},
      {"sales", Shelf(pluss::make_series({100.0, 150.0, 90.0}))},
  }, Shelf(pluss::make_note({"o1", "o2", "o3"})));
  std::cout << orders; std::cout << "\n";
  auto catalog = orders.kindelize();
  std::cout << catalog.nkeys() << "\n";
  for (const auto& key : catalog.keys()) {
    std::cout << key << ": " << catalog.keys(key).size() << " cases\n";
  }
  return 0;
}
