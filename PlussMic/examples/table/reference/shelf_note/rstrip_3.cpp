#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto ids = Shelf(pluss::make_note({"4455##", "##7788", "#203930"}));
  auto out = ids.nt().rstrip("#");
  std::cout << out; std::cout << "\n";
  return 0;
}
