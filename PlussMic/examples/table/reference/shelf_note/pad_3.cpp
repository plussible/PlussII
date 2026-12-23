#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto codes = Shelf(pluss::make_note({"A", "BB", "CCCC"}));
  try {
    auto bad = codes.nt().pad(-1);
  } catch (const pluss::Error& e) {
    std::cout << e.message();
  }
  return 0;
}
