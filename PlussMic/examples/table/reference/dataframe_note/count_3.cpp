#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto repeats = DataFrame({
      {"text", Shelf(pluss::make_note(
          {"ababab", "aaaa", "xyz", "x"}),
          pluss::make_series(std::vector<bool>{true, true, true, false}))},
  });

  auto out5 = repeats.nt().count("a", {.regex = true, .limit = 2});
  std::cout << out5; std::cout << "\n";
  return 0;
}
