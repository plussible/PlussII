#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto values = Shelf(pluss::make_series({2.0, 4.0, 6.0, 8.0}));
  try {
    auto bad = values.se(ErrorTarget::Median);
  } catch (const pluss::Error& e) {
    std::cout << e.message();
  }
  return 0;
}
