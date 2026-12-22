#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto towns = Shelf(pluss::make_note({"Tema", "Tema West", "Kumasi"}));

  auto substring = towns.replace("Tema", "Tamale");
  auto exact = towns.replace(pluss::make_note({"Tema"}), pluss::make_note({"Tamale"}));
  std::cout << substring; std::cout << "\n";
  std::cout << exact; std::cout << "\n";
  return 0;
}
