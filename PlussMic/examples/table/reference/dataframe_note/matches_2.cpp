#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto codes = DataFrame({
      {"code", Shelf(pluss::make_note(
          {"A123", "A123XYZ", "123A", "x"}),
          pluss::make_series(std::vector<bool>{true, true, true, false}))},
  });
  auto same_as_fullmatch = codes.nt().matches("A[0-9]+", true);
  std::cout << same_as_fullmatch; std::cout << "\n";
  return 0;
}
