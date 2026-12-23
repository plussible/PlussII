#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto rows = DataFrame({
      {"csv", Shelf(pluss::make_note(
          {"a, b,c", "x , y", "single", "z"}),
          pluss::make_series(std::vector<bool>{true, true, true, false}))},
  });
  std::cout << rows; std::cout << "\n";

  auto out3 = rows.features({"csv"}).nt().split(
      R"(\s*,\s*)", {.regex = true, .prefix = "field"});
  std::cout << out3; std::cout << "\n";
  return 0;
}
