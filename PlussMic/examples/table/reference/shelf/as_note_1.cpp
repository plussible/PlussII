#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto names = Shelf(pluss::make_note({" Ada ", "BOLA", " chen "}));

  auto out = Shelf(names.as_note().strip().lower());
  std::cout << out; std::cout << "\n";
  return 0;
}
