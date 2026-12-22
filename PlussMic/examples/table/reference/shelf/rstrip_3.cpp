#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto t = Shelf(pluss::make_note({"  Accra ", "Tema  ", " Kumasi"}));
  Shelf bad;
  try {
    std::cout << bad.rstrip() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "rstrip: " << e.message() << "\n";
  }
  return 0;
}
