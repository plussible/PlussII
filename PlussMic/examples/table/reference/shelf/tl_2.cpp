#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto numbers = Shelf(pluss::make_series({10.0, 20.0, 30.0}));
  try {
    auto bad = numbers.tl();
  } catch (const pluss::Error& e) {
    std::cout << e.message();
  }
  return 0;
}
