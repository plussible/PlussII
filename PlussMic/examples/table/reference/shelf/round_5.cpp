#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto pi_ish = Shelf(pluss::make_series({3.14159, 2.71828, -1.23456}));
  Shelf bad;
  try {
    auto out2 = bad.round(2);
  } catch (const pluss::Error& e) {
    std::cout << "round: " << e.message() << "\n";
  }
  return 0;
}
