#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto prices = Shelf(pluss::make_series({10.0, 20.0, 30.0}));
  Shelf bad;
  try {
    auto out = bad.rdiv(4.0);
  } catch (const pluss::Error& e) {
    std::cout << "rdiv: " << e.message() << "\n";
  }
  return 0;
}
