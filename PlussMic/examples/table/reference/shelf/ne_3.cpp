#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto names = Shelf(pluss::make_note({"Ada", "Bola", "Chen"}));
  auto out_names = names.ne("Bola");
  std::cout << out_names; std::cout << "\n";
  return 0;
}
