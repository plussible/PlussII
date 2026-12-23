#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto mixed = DataFrame({
      {"text", Shelf(pluss::make_note(
          {"banana", "BANANA", "no match", "x"}),
          pluss::make_series(std::vector<bool>{true, true, true, false}))},
  });

  auto out3 = mixed.nt().count("ANA", {.case_sensitive = true});
  std::cout << out3; std::cout << "\n";

  auto out4 = mixed.nt().count("ANA", {.case_sensitive = false});
  std::cout << out4; std::cout << "\n";
  return 0;
}
