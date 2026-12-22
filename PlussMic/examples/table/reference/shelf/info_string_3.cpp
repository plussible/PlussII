#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto names = Shelf(pluss::make_note({"Ada", "Bola"}));

  auto out = names.info_string();
  std::cout << out; std::cout << "\n";
  return 0;
}
