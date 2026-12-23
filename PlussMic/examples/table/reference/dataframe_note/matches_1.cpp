#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto codes = DataFrame({
      {"code", Shelf(pluss::make_note(
          {"A123", "A123XYZ", "123A", "x"}),
          pluss::make_series(std::vector<bool>{true, true, true, false}))},
  });
  std::cout << codes; std::cout << "\n";

  auto start_only = codes.nt().matches("A[0-9]+");
  std::cout << start_only; std::cout << "\n";

  auto whole_cell = codes.nt().matches("A[0-9]+", true);
  std::cout << whole_cell; std::cout << "\n";
  return 0;
}
