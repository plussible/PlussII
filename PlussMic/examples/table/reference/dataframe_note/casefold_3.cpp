#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto roles_a = DataFrame({
      {"role", Shelf(pluss::make_note({"MEMBER", "Guest", "Admin"}))},
  });
  DataFrame bad;
  try {
    auto folded = bad.nt().casefold();
  } catch (const pluss::Error& e) {
    std::cout << "casefold: " << e.message() << "\n";
  }
  return 0;
}
