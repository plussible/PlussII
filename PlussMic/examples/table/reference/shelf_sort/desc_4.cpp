#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto values = Shelf(pluss::make_series({30.0, 10.0, 20.0}));
  Shelf bad;
  try {
    std::cout << bad.sort().desc();
  } catch (const pluss::Error& e) {
    std::cout << "desc: " << e.message() << "\n";
  }
  return 0;
}
