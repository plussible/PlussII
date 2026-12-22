#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto with_gap = Shelf(
      pluss::make_series({1.0, 100.0, 5.0, 9.0}),
      pluss::make_series(std::vector<bool>{true, false, true, true})
  );
  auto out3 = with_gap.median();
  std::cout << out3.to_dbl();
  return 0;
}
