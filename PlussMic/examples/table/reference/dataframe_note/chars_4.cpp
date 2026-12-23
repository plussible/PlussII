#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto words = DataFrame({
      {"text", Shelf(pluss::make_note(
          {"hello world", "Accra", "ab", "x"}),
          pluss::make_series(std::vector<bool>{true, true, true, false}))},
  });
  auto out4 = words.nt().chars(0, std::nullopt, 2);
  std::cout << out4; std::cout << "\n";
  return 0;
}
