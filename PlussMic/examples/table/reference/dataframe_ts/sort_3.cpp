#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto with_nat = DataFrame(
      {{"value", Shelf(pluss::make_series({99.0, 20.0, 10.0}))}},
      Shelf(pluss::make_timeline({
          "",
          "2024-01-02T00:00:00Z",
          "2024-01-01T00:00:00Z",
      })));
  std::cout << with_nat; std::cout << "\n";

  auto nat_last = with_nat.ts().sort();
  std::cout << nat_last; std::cout << "\n";

  auto nat_first = with_nat.ts().sort(true, false);
  std::cout << nat_first; std::cout << "\n";
  return 0;
}
