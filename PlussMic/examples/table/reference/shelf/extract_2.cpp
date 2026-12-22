#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto parts = Shelf(pluss::make_note({"A-100", "B-205", "C", "D-400"}));
  auto out2 = parts.extract("([A-Z])-([0-9]+)");
  std::cout << out2; std::cout << "\n";
  return 0;
}
