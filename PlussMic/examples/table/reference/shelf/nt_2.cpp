#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto numbers = Shelf(pluss::make_series({1.0, 2.0}));
  auto accessor = numbers.nt();  // does not throw

  try {
    auto bad = accessor.lower();
  } catch (const pluss::Error& e) {
    std::cout << e.message();
  }
  return 0;
}
