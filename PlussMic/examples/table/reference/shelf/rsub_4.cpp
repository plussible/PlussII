#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto prices = Shelf(pluss::make_series({10.0, 20.0, 30.0}));
  Shelf bad;
  try {
    auto out = bad.rsub(5.0);
  } catch (const pluss::Error& e) {
    std::cout << "rsub: " << e.message() << "\n";
  }
  return 0;
}
