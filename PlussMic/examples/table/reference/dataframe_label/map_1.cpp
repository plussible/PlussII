#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto orders = DataFrame(
      {{"sales", Shelf(pluss::make_series({100.0, 200.0, 150.0, 90.0}))}});
  auto tagged = orders.labels().set(Shelf(pluss::make_note({"r1", "r2", "r3", "r4"})));
  std::cout << tagged; std::cout << "\n";

  auto out = tagged.labels().map([](const ShelfValue& v) {
    return ShelfValue(Shelf(pluss::make_note(std::vector<std::string>{v.to_str() + "!"})));
  });
  std::cout << out; std::cout << "\n";
  return 0;
}
