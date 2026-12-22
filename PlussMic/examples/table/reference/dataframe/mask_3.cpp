#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto orders = DataFrame({
      {"score", Shelf(pluss::make_series({45.0, 88.0, 30.0}))},
      {"bonus", Shelf(pluss::make_series({5.0, 10.0, 2.0}))},
  });
  auto low = orders.features("score") < 50.0;
  DataFrame bad;
  try {
    auto scoped = bad.mask(low, {"score"});
  } catch (const pluss::Error& e) {
    std::cout << "mask: " << e.message() << "\n";
  }
  return 0;
}
