#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto amounts = Shelf(pluss::make_series({17.0, 26.0, 33.0}));
  Shelf bad;
  try {
    auto out = bad.rfloordiv(100.0);
  } catch (const pluss::Error& e) {
    std::cout << "rfloordiv: " << e.message() << "\n";
  }
  return 0;
}
