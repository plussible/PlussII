#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto codes = DataFrame({
      {"code", Shelf(pluss::make_note({"A", "BB", "CCCC", ""}),
          pluss::make_series(std::vector<bool>{true, true, true, false}))},
  });
  try {
    auto bad = codes.nt().pad(-1);
  } catch (const pluss::Error& e) {
    std::cout << e.message();
  }
  return 0;
}
