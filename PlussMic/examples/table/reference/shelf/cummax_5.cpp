#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto scores = Shelf(pluss::make_series({10.0, 30.0, 20.0, 50.0}));
  Shelf bad;
  try {
    auto out = bad.cummax();
  } catch (const pluss::Error& e) {
    std::cout << "cummax: " << e.message() << "\n";
  }
  return 0;
}
