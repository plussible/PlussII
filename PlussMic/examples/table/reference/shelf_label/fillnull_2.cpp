#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto with_nat = Shelf(pluss::make_series({1.0, 2.0, 3.0}))
      .label().set(Shelf(pluss::make_timeline(
          {"2024-01-01T00:00:00Z", "", "2024-01-03T00:00:00Z"})));
  std::cout << with_nat; std::cout << "\n";

  auto filled2 = with_nat.label().fillnull(pluss::make_timeline("2024-01-02T00:00:00Z"));
  std::cout << filled2; std::cout << "\n";
  return 0;
}
