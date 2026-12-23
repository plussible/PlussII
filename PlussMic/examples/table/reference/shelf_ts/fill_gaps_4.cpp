#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto leading_gap = Shelf(
      pluss::make_series({10.0, 20.0, 30.0}),
      pluss::make_series(std::vector<bool>{false, true, true})
  );
  auto out3 = leading_gap.ts().fill_gaps();
  std::cout << out3; std::cout << "\n";
  return 0;
}
