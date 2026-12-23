#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto entries = DataFrame({
      {"entry", Shelf(pluss::make_note(
          {"key=value", "no-equals", "a=b=c", "x"}),
          pluss::make_series(std::vector<bool>{true, true, true, false}))},
  });
  std::cout << entries; std::cout << "\n";

  auto out1 = entries.features({"entry"}).nt().partition("=");
  std::cout << out1; std::cout << "\n";
  return 0;
}
