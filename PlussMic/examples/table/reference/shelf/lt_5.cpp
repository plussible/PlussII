#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto scores = Shelf(pluss::make_series({72.0, 85.0, 91.0}));
  Shelf bad;
  try {
    auto out = bad.lt(85.0);
  } catch (const pluss::Error& e) {
    std::cout << "lt: " << e.message() << "\n";
  }
  return 0;
}
