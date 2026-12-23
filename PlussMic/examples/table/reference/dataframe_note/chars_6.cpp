#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto words = DataFrame({
      {"text", Shelf(pluss::make_note(
          {"hello world", "Accra", "ab", "x"}),
          pluss::make_series(std::vector<bool>{true, true, true, false}))},
  });
  DataFrame bad;
  try {
    auto out1 = bad.nt().chars(0, 5);
  } catch (const pluss::Error& e) {
    std::cout << "chars: " << e.message() << "\n";
  }
  return 0;
}
