#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto values = Shelf(pluss::make_series({2.0, 4.0, 6.0, 8.0}));
  Shelf bad;
  try {
    auto out2 = bad.var(false);
  } catch (const pluss::Error& e) {
    std::cout << "var: " << e.message() << "\n";
  }
  return 0;
}
