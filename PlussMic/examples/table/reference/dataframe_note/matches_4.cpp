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
    auto start_only = bad.nt().matches("A[0-9]+");
  } catch (const pluss::Error& e) {
    std::cout << "matches: " << e.message() << "\n";
  }
  return 0;
}
