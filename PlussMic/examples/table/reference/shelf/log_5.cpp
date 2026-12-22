#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto edge_cases = Shelf(pluss::make_series({0.0, -5.0}));
  Shelf bad;
  try {
    auto out2 = bad.log();
  } catch (const pluss::Error& e) {
    std::cout << "log: " << e.message() << "\n";
  }
  return 0;
}
