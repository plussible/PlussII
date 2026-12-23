#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto roles_a = DataFrame({
      {"role", Shelf(pluss::make_note({"MEMBER", "Guest", "Admin"}))},
  });
  auto roles_b = DataFrame({
      {"role", Shelf(pluss::make_note({"member", "GUEST", "admin"}))},
  });

  auto raw_eq = roles_a.eq(roles_b);
  std::cout << raw_eq; std::cout << "\n";

  auto folded_eq = roles_a.nt().casefold().eq(roles_b.nt().casefold());
  std::cout << folded_eq; std::cout << "\n";
  return 0;
}
