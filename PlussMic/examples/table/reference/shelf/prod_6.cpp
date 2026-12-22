#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto factors = Shelf(pluss::make_series({2.0, 3.0, 4.0}));
  Shelf bad;
  try {
    auto out = bad.prod();
  } catch (const pluss::Error& e) {
    std::cout << "prod: " << e.message() << "\n";
  }
  return 0;
}
