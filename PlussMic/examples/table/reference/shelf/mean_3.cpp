#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto all_missing = Shelf(
      pluss::make_series({10.0, 20.0}),
      pluss::make_series(std::vector<bool>{false, false})
  );
  try {
    auto bad = all_missing.mean();
  } catch (const pluss::Error& e) {
    std::cout << e.message();
  }
  return 0;
}
