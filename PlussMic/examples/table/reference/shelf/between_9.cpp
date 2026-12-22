#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto scores = Shelf(pluss::make_series({10.0, 20.0, 30.0, 40.0, 50.0}));
  Shelf bad;
  try {
    auto out = bad.between(20.0, 40.0, true);
  } catch (const pluss::Error& e) {
    std::cout << "between: " << e.message() << "\n";
  }
  return 0;
}
