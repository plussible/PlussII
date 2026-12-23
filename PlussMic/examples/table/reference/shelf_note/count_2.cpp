#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto repeats = Shelf(pluss::make_note({"ababab", "aaaa", "xyz", "x"}),
      pluss::make_series(std::vector<bool>{true, true, true, false}));
  auto out3 = repeats.nt().count("a", {.regex = true, .limit = 2});
  std::cout << out3; std::cout << "\n";
  return 0;
}
