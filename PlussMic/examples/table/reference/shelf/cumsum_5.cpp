#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto values = Shelf(pluss::make_series({10.0, 20.0, 30.0, 40.0}));
  Shelf bad;
  try {
    auto out = bad.cumsum();
  } catch (const pluss::Error& e) {
    std::cout << "cumsum: " << e.message() << "\n";
  }
  return 0;
}
