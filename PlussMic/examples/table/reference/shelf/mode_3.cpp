#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto mostly_missing = Shelf(
      pluss::make_series({10.0, 10.0, 1.0, 1.0, 1.0}),
      pluss::make_series(std::vector<bool>{true, true, false, false, false})
  );
  auto out3 = mostly_missing.mode();
  std::cout << out3; std::cout << "\n";
  return 0;
}
