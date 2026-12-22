#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto numbers = Shelf(pluss::make_series({1.0, 0.0}));
  try {
    auto bad = numbers.any();
  } catch (const pluss::Error& e) {
    std::cout << e.message();
  }
  return 0;
}
