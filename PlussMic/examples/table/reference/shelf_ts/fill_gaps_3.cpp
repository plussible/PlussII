#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto with_gap = Shelf(
      pluss::make_series({10.0, 20.0, 30.0, 40.0}),
      pluss::make_series(std::vector<bool>{true, false, true, true})
  );
  auto zeroed = with_gap.ts().fill_gaps(pluss::subsp::stats::ts::GapFillMode::Zero);
  std::cout << zeroed; std::cout << "\n";

  auto constant = with_gap.ts().fill_gaps(pluss::subsp::stats::ts::GapFillMode::Constant, -1.0);
  std::cout << constant; std::cout << "\n";
  return 0;
}
