#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto ids = Shelf(pluss::make_note({"#203930", "##7788", "4455##"}));
  auto out = ids.nt().lstrip("#");
  std::cout << out; std::cout << "\n";
  return 0;
}
