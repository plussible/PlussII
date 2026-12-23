#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto parts = Shelf(pluss::make_note({"A-100", "B-205", "C", "D-400"}));
  auto out = parts.nt().extract("([A-Z])-([0-9]+)", {"code", "id"});
  std::cout << out; std::cout << "\n";
  return 0;
}
