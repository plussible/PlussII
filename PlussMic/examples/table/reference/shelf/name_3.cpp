#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto balance = Shelf(pluss::make_series({100.0, 250.5, 75.25}));
  try {
    auto bad = balance.name("");
  } catch (const pluss::Error& e) {
    std::cout << e.message();
  }
  return 0;
}
