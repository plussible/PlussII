#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto roles_a = DataFrame({
      {"role", Shelf(pluss::make_note({"MEMBER", "Guest", "Admin"}))},
  });
  std::cout << roles_a; std::cout << "\n";

  auto folded = roles_a.nt().casefold();
  std::cout << folded; std::cout << "\n";
  return 0;
}
