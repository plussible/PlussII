#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto samples = Shelf(pluss::make_note({"hi", "a.b", "xyz", "x"}),
      pluss::make_series(std::vector<bool>{true, true, true, false}));
  std::cout << samples; std::cout << "\n";

  auto out1 = samples.nt().findall(".");
  std::cout << out1; std::cout << "\n";

  auto out2 = samples.nt().findall(".", {.regex = false});
  std::cout << out2; std::cout << "\n";
  return 0;
}
