#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto cities = Shelf(pluss::make_note({"Accra", "Tema", "Accra", "Kumasi", "Tema"}));
  try {
    auto bad = cities.duplicated(true, true);
  } catch (const pluss::Error& e) {
    std::cout << e.message();
  }
  return 0;
}
