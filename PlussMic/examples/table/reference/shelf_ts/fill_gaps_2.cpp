#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto with_gap = Shelf(
      pluss::make_series({10.0, 20.0, 30.0, 40.0}),
      pluss::make_series(std::vector<bool>{true, false, true, true})
  );
  auto out2 = with_gap.ts().fill_gaps(pluss::subsp::stats::ts::GapFillMode::Backward);
  std::cout << out2; std::cout << "\n";
  return 0;
}
