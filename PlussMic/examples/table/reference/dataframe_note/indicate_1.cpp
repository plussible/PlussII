#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto tagged = DataFrame({
      {"tags", Shelf(pluss::make_note(
          {"red|blue", "blue|green", "red", "x"}),
          pluss::make_series(std::vector<bool>{true, true, true, false}))},
  });
  std::cout << tagged; std::cout << "\n";

  auto out1 = tagged.features({"tags"}).nt().indicate();
  std::cout << out1; std::cout << "\n";
  return 0;
}
