#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto codes = Shelf(pluss::make_note({"gh-001", "Gh-002", "GH-003"}));
  Shelf bad;
  try {
    auto out = bad.nt().upper();
  } catch (const pluss::Error& e) {
    std::cout << "upper: " << e.message() << "\n";
  }
  return 0;
}
