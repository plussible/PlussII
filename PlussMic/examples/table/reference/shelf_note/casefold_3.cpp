#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto roles = Shelf(pluss::make_note({"MEMBER", "Guest", "Admin"}));
  Shelf bad;
  try {
    auto out = bad.nt().casefold();
  } catch (const pluss::Error& e) {
    std::cout << "casefold: " << e.message() << "\n";
  }
  return 0;
}
