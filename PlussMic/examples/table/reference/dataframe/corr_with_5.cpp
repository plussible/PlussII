#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto this_run = DataFrame({
      {"x", Shelf(pluss::make_series({1.0, 2.0, 3.0, 4.0}))},
      {"y", Shelf(pluss::make_series({2.0, 4.0, 6.0, 8.0}))},
  });

  auto other_run = DataFrame({
      {"x", Shelf(pluss::make_series({2.0, 4.0, 5.0, 8.0}))},
      {"y", Shelf(pluss::make_series({1.0, 3.0, 2.0, 4.0}))},
  });
  DataFrame bad;
  try {
    auto out = bad.corr_with(other_run);
  } catch (const pluss::Error& e) {
    std::cout << "corr_with: " << e.message() << "\n";
  }
  return 0;
}
