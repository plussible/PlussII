#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto base = Shelf(pluss::make_series({2.0, 3.0, 4.0}));
  Shelf bad;
  try {
    auto out = bad.rpow(3.0);
  } catch (const pluss::Error& e) {
    std::cout << "rpow: " << e.message() << "\n";
  }
  return 0;
}
