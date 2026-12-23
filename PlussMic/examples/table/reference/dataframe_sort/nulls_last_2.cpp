#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto df = DataFrame({
      {"sales", Shelf(pluss::make_series({120.0, 100.0, 90.0}),
                       pluss::make_series(std::vector<bool>{true, false, true}))},
  });
  DataFrame bad;
  try {
    auto out = bad.sort().by("sales").nulls_last().yield();
  } catch (const pluss::Error& e) {
    std::cout << "nulls_last: " << e.message() << "\n";
  }
  return 0;
}
