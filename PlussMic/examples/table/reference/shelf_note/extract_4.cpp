#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto parts = Shelf(pluss::make_note({"A-100", "B-205", "C", "D-400"}));
  Shelf bad;
  try {
    auto out = bad.nt().extract("([A-Z])-([0-9]+)", {"code", "id"});
  } catch (const pluss::Error& e) {
    std::cout << "extract: " << e.message() << "\n";
  }
  return 0;
}
