#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto langs = DataFrame({
      {"langs", Shelf(pluss::make_note(
          {"pear, plum", "pear, fig", "just-one-word", "mars"}),
          pluss::make_series(std::vector<bool>{true, true, true, false}))},
  });
  std::cout << langs; std::cout << "\n";

  auto out2 = langs.features({"langs"}).nt().indicate(", ", "know_");
  std::cout << out2; std::cout << "\n";
  return 0;
}
