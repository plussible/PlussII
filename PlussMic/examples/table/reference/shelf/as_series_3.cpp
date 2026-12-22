#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto scores = Shelf(pluss::make_series({-2.5, 0.0, 3.5}));
  Shelf bad;
  try {
    auto out = Shelf(bad.as_series() + 5.0);
  } catch (const pluss::Error& e) {
    std::cout << "as_series: " << e.message() << "\n";
  }
  return 0;
}
