#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto scores = Shelf(pluss::make_series({10.0, 20.0, 30.0}));
  Shelf bad;
  try {
    auto out = bad.mean();
  } catch (const pluss::Error& e) {
    std::cout << "mean: " << e.message() << "\n";
  }
  return 0;
}
