#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto numbers = Shelf(pluss::make_series({10.0, 20.0, 30.0}));
  Shelf bad;
  try {
    auto [rows, cols] = bad.shape();
  } catch (const pluss::Error& e) {
    std::cout << "shape: " << e.message() << "\n";
  }
  return 0;
}
