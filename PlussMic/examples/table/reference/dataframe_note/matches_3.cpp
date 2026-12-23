#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto codes = DataFrame({
      {"code", Shelf(pluss::make_note(
          {"A123", "A123XYZ", "123A", "x"}),
          pluss::make_series(std::vector<bool>{true, true, true, false}))},
  });
  try {
    auto bad = codes.nt().matches("[unclosed");
  } catch (const pluss::Error& e) {
    std::cout << e.message();
  }
  return 0;
}
