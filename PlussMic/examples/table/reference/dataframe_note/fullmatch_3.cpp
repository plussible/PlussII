#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto codes = DataFrame({
      {"code", Shelf(pluss::make_note(
          {"A123", "A123XYZ", "123A", "x"}),
          pluss::make_series(std::vector<bool>{true, true, true, false}))},
  });
  DataFrame bad;
  try {
    auto out = bad.nt().fullmatch("A[0-9]+");
  } catch (const pluss::Error& e) {
    std::cout << "fullmatch: " << e.message() << "\n";
  }
  return 0;
}
