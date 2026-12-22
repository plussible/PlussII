#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto balance = Shelf(pluss::make_series({100.0, 250.5, 75.25}));
  Shelf bad;
  try {
    std::cout << bad.named();
  } catch (const pluss::Error& e) {
    std::cout << "named: " << e.message() << "\n";
  }
  return 0;
}
