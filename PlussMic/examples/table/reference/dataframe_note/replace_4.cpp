#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto emails = DataFrame({
      {"email", Shelf(pluss::make_note(
          {"alice@example", "bob@test", "invalid", "x"}),
          pluss::make_series(std::vector<bool>{true, true, true, false}))},
  });
  std::cout << emails; std::cout << "\n";

  auto out4 = emails.nt().replace(
      R"((\w+)@(\w+))", "$2#$1", {.regex = true});
  std::cout << out4; std::cout << "\n";
  return 0;
}
