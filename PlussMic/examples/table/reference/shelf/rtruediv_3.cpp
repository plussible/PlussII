#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto prices = Shelf(pluss::make_series({10.0, 20.0, 30.0}));
  Shelf bad;
  try {
    auto out = bad.rtruediv(4.0);
  } catch (const pluss::Error& e) {
    std::cout << "rtruediv: " << e.message() << "\n";
  }
  return 0;
}
