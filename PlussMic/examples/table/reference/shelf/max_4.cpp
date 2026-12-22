#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto with_gap = Shelf(
      pluss::make_series({30.0, 100.0, 50.0}),
      pluss::make_series(std::vector<bool>{true, false, true})
  );
  auto out4 = with_gap.max();
  std::cout << out4.to_dbl();
  return 0;
}
