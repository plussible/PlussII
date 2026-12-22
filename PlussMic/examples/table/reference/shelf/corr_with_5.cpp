#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto small = Shelf(pluss::make_series({1.0, 2.0}));
  auto small_other = Shelf(pluss::make_series({3.0, 4.0}));
  Shelf bad;
  try {
    auto out2 = bad.corr_with(small_other, ShelfCorrMethod::Pearson, 5);
  } catch (const pluss::Error& e) {
    std::cout << "corr_with: " << e.message() << "\n";
  }
  return 0;
}
