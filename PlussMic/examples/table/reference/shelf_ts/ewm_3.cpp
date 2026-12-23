#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto with_gap = Shelf(
      pluss::make_series({10.0, 20.0, 30.0}),
      pluss::make_series(std::vector<bool>{true, false, true})
  );

  auto counts_gap = with_gap.ts().ewm(0.5);
  auto skips_gap = with_gap.ts().ewm(0.5, WindowStatistic::Mean, true, true, 1, true);
  std::cout << counts_gap; std::cout << "\n";
  std::cout << skips_gap; std::cout << "\n";
  return 0;
}
