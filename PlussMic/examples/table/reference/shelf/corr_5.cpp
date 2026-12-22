#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto constant = Shelf(pluss::make_series({5.0, 5.0, 5.0}));
  auto varying = Shelf(pluss::make_series({1.0, 2.0, 3.0}));
  Shelf bad;
  try {
    auto out4 = bad.corr(varying);
  } catch (const pluss::Error& e) {
    std::cout << "corr: " << e.message() << "\n";
  }
  return 0;
}
