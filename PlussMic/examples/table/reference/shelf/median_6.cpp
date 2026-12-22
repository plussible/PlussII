#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto scores2 = Shelf(pluss::make_series({1.0, 3.0, 5.0, 9.0}));
  Shelf bad;
  try {
    auto out2 = bad.median();
  } catch (const pluss::Error& e) {
    std::cout << "median: " << e.message() << "\n";
  }
  return 0;
}
