#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto words = DataFrame({
      {"word", Shelf(pluss::make_note(
          {"banana", "aardvark", "xyz", "x"}),
          pluss::make_series(std::vector<bool>{true, true, true, false}))},
  });
  std::cout << words; std::cout << "\n";

  auto out3 = words.nt().replace("a", "X", {.limit = 2});
  std::cout << out3; std::cout << "\n";
  return 0;
}
