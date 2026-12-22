#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto frame = DataFrame({
      {"city", Shelf(pluss::make_note({"Accra", "Tema", "Accra", "Kumasi"}))},
      {"units", Shelf(pluss::make_series({2.0, 2.0, 5.0, 1.0}))},
  });
  std::cout << frame.ndistinct(false) << "\n";
  return 0;
}
