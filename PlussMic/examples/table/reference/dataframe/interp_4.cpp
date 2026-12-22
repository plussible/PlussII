#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto readings = DataFrame({
      {"reading", Shelf(pluss::make_series({
          0.0,
          10.0,
          0.0,
          0.0,
          40.0,
          0.0}), pluss::make_series(std::vector<bool>{false, true, false, false, true, false}))},
  });
  DataFrame bad;
  try {
    auto partially_interpolated = bad.interp({}, 1);
  } catch (const pluss::Error& e) {
    std::cout << "interp: " << e.message() << "\n";
  }
  return 0;
}
