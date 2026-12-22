#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto scores = Shelf(pluss::make_series({10.0, 25.0, 30.0, 15.0}));
  Shelf bad;
  try {
    auto out = bad.filter(scores.gt(20.0));
  } catch (const pluss::Error& e) {
    std::cout << "filter: " << e.message() << "\n";
  }
  return 0;
}
