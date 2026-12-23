#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto orders = DataFrame({
      {"text", Shelf(pluss::make_note(
          {"1 2 3 4", "10 20", "no digits", "x"}),
          pluss::make_series(std::vector<bool>{true, true, true, false}))},
  });
  std::cout << orders; std::cout << "\n";

  auto out3 = orders.features({"text"}).nt().findall(R"(\d+)", {.regex = true});
  std::cout << out3; std::cout << "\n";
  return 0;
}
