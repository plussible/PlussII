#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto codes = Shelf(pluss::make_note({"gh-001", "Gh-002", "GH-003"}));
  auto out = codes.nt().upper();
  std::cout << out; std::cout << "\n";
  return 0;
}
