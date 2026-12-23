#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto df = DataFrame({
      {"city",  Shelf(pluss::make_note({"Tema", "Accra", "Accra", "Tema"}))},
      {"sales", Shelf(pluss::make_series({200.0, 90.0, 100.0, 120.0}))},
  });

  auto ord = df.sort().by("sales").desc().order();
  std::cout << ord; std::cout << "\n";

  auto taken = df.take(ord);
  std::cout << "take(order()):\n" << taken;
  return 0;
}
