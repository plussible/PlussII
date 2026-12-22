#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto readings = DataFrame({
      {"delta", Shelf(pluss::make_series({-5.0, 3.0, 0.0, -2.5}), pluss::make_series(std::vector<bool>{true, true, false, true}))},
      {"city",  pluss::make_note({"Accra", "Tema", "Kumasi", "Ho"})},
  });

  std::cout << readings; std::cout << "\n";
  auto magnitudes = readings.abs();
  std::cout << magnitudes; std::cout << "\n";
  return 0;
}
