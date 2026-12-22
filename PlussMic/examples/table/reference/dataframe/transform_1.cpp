#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto orders = DataFrame({
      {"id",    Shelf(pluss::make_series({1, 2, 3}))},
      {"sales", Shelf(pluss::make_series({100.0, 120.0, 90.0}))},
      {"city",  Shelf(pluss::make_note({"Accra", "Tema", "Kumasi"}))},
  });
  std::cout << orders; std::cout << "\n";
  auto clipped = orders.transform([](const Shelf& t) {
    return t.kind() == ShelfKind::Series ? t.clip(0.0, 110.0) : t;
  });
  std::cout << clipped; std::cout << "\n";
  return 0;
}
