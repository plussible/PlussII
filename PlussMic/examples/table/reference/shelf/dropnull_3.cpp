#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto all_missing = Shelf(
      pluss::make_series({1.0, 2.0, 3.0}),
      pluss::make_series(std::vector<bool>{false, false, false})
  );
  auto out3 = all_missing.dropnull();
  std::cout << out3; std::cout << "\n";
  return 0;
}
