#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto sales = Shelf(pluss::make_series({100.0, 200.0, 150.0}));
  Shelf bad;
  try {
    std::cout << bad.label().values();
  } catch (const pluss::Error& e) {
    std::cout << "values: " << e.message() << "\n";
  }
  return 0;
}
