#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto cities = Shelf(pluss::make_note({"Accra", "TEMA", "Kumasi"}));
  Shelf bad;
  try {
    auto lowered = bad.nt().lower();
  } catch (const pluss::Error& e) {
    std::cout << "nt: " << e.message() << "\n";
  }
  return 0;
}
