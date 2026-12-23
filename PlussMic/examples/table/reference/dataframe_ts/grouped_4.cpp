#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto numeric_groups = DataFrame({
      {"group_id", Shelf(pluss::make_series({1, 1, 2, 2}))},
      {"load",     Shelf(pluss::make_series({10.0, 20.0, 15.0, 30.0}))},
  });
  DataFrame bad;
  try {
    auto out2 = bad.ts().grouped("group_id", 2);
  } catch (const pluss::Error& e) {
    std::cout << "grouped: " << e.message() << "\n";
  }
  return 0;
}
