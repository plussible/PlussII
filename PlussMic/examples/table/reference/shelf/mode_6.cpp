#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto empty = Shelf(pluss::make_series(std::vector<double>{}));
  try {
    auto bad = empty.mode();
  } catch (const pluss::Error& e) {
    std::cout << e.message();
  }
  return 0;
}
