#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto samples = DataFrame({
      {"text", Shelf(pluss::make_note({"hi", "a.b", "xyz", "x"}),
          pluss::make_series(std::vector<bool>{true, true, true, false}))},
  });
  std::cout << samples; std::cout << "\n";

  auto out1 = samples.features({"text"}).nt().findall(".");
  std::cout << out1; std::cout << "\n";

  auto out2 = samples.features({"text"}).nt().findall(".", {.regex = false});
  std::cout << out2; std::cout << "\n";
  return 0;
}
