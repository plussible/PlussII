#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto sales = DataFrame({
      {"city",   Shelf(pluss::make_note({"Accra", "Tema", "Kumasi"}))},
      {"amount", Shelf(pluss::make_series({320.0, 180.0, 240.0}))},
  });

  auto chart = sales.plot().bar("city", "amount");

  std::cout << "panes: " << chart.panes().size() << "\n";
  return 0;
}
