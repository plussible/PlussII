#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto flat = Shelf(pluss::make_series({5.0, 5.0, 5.0, 5.0}));
  Shelf bad;
  try {
    auto out2 = bad.skew();
  } catch (const pluss::Error& e) {
    std::cout << "skew: " << e.message() << "\n";
  }
  return 0;
}
