#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto scores = Shelf(pluss::make_series({10.0, 25.0, 30.0, 15.0}));
  try {
    auto bad_mask = pluss::make_series(std::vector<bool>{true, false});
    auto bad = scores.filter(bad_mask);
  } catch (const pluss::Error& e) {
    std::cout << e.message();
  }
  return 0;
}
