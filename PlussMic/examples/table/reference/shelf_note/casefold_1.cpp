#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto roles = Shelf(pluss::make_note({"MEMBER", "Guest", "Admin"}));
  auto out = roles.nt().casefold();
  std::cout << out; std::cout << "\n";
  return 0;
}
