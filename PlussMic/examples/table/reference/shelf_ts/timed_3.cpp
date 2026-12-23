#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto bad_axis = Shelf(pluss::make_series(std::vector<std::int64_t>{0, 2'000'000'000, 1'000'000'000}));
  auto values = Shelf(pluss::make_series({10.0, 20.0, 30.0}));
  try {
    auto bad = values.ts().timed(bad_axis, 1'000'000'000);
  } catch (const pluss::Error& e) {
    std::cout << e.message();
  }
  return 0;
}
