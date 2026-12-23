#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto codes = DataFrame({
      {"code", Shelf(pluss::make_note(
          {"A123", "A123XYZ", "123A", "x"}),
          pluss::make_series(std::vector<bool>{true, true, true, false}))},
  });
  auto out2 = codes.nt().fullmatch("^A[0-9]+$");
  std::cout << out2; std::cout << "\n";
  return 0;
}
