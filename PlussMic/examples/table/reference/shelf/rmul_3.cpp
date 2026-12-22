#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto s = Shelf(pluss::make_series({4.0, 1.0, 3.0}));
  Shelf bad;
  try {
    std::cout << bad.rmul(10.0) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "rmul: " << e.message() << "\n";
  }
  return 0;
}
