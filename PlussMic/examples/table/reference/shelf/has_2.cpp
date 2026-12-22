#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto names = Shelf(pluss::make_note({"Ada", "Bola", "Chen"}));

  auto out = names.has("Bola");
  std::cout << out; std::cout << "\n";
  return 0;
}
