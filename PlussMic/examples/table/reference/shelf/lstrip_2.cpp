#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto t = Shelf(pluss::make_note({"  Accra ", "Tema  ", " Kumasi"}));
  std::cout << t << "\n";
  std::cout << t.lstrip() << "\n";
  return 0;
}
