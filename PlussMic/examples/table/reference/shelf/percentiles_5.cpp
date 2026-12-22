#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto scores = Shelf(pluss::make_series({10.0, 20.0, 30.0, 40.0}));
  try {
    auto bad = scores.percentiles({0.5, 1.5});
  } catch (const pluss::Error& e) {
    std::cout << e.message();
  }
  return 0;
}
