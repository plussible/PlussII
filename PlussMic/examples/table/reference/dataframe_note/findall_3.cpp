#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto orders = DataFrame({
      {"text", Shelf(pluss::make_note(
          {"1 2 3 4", "10 20", "no digits", "x"}),
          pluss::make_series(std::vector<bool>{true, true, true, false}))},
  });
  auto out4 = orders.features({"text"}).nt().findall(
      R"(\d+)", {.regex = true, .limit = 2});
  std::cout << out4; std::cout << "\n";
  return 0;
}
