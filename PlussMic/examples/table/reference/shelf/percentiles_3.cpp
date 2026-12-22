#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto with_gap = Shelf(
      pluss::make_series({10.0, 100.0, 20.0, 30.0, 40.0}),
      pluss::make_series(std::vector<bool>{true, false, true, true, true})
  );
  auto out3 = with_gap.percentiles();
  std::cout << out3; std::cout << "\n";
  return 0;
}
