#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto names = Shelf(pluss::make_note({"Ada", "Bola", "Chen", "Ada"}));
  auto allowed = Shelf(pluss::make_note({"Ada", "Chen"}));

  auto out = names.has(allowed);
  std::cout << out; std::cout << "\n";
  return 0;
}
