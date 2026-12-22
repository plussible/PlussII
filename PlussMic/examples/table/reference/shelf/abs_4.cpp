#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto deltas = Shelf(pluss::make_series({-2.5, 0.0, 3.5}));
  Shelf bad;
  try {
    auto out = bad.abs();
  } catch (const pluss::Error& e) {
    std::cout << "abs: " << e.message() << "\n";
  }
  return 0;
}
