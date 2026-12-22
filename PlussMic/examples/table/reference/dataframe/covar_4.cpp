#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto sample = DataFrame({
      {"x", Shelf(pluss::make_series({1.0, 2.0, 3.0, 4.0}))},
      {"y", Shelf(pluss::make_series({2.0, 4.0, 6.0, 8.0}))},
      {"z", Shelf(pluss::make_series({4.0, 1.0, 3.0, 2.0}))},
      {"city", Shelf(pluss::make_note({"A", "B", "C", "D"}))},
  });
  DataFrame bad;
  try {
    bad.covar({}, true);
  } catch (const pluss::Error& e) {
    std::cout << "covar: " << e.message() << "\n";
  }
  return 0;
}
