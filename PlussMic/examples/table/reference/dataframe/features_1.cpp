#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto orders = DataFrame({
      {"id",    pluss::make_series({1, 2, 3})},
      {"sales", pluss::make_series({100.0, 120.0, 90.0})},
      {"city",  pluss::make_note({"Accra", "Tema", "Kumasi"})},
  }, pluss::make_note({"p1", "p2", "p3"}));

  std::cout << orders; std::cout << "\n";
  for (const auto& name : orders.features()) {
    std::cout << name << " ";
  }
  return 0;
}
