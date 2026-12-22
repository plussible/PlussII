#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto a = Shelf(pluss::make_series({10.0, 20.0, 30.0}));
  auto b = Shelf(pluss::make_series({15.0, 10.0, 35.0}));
  Shelf bad;
  try {
    auto out = bad.matmul(b);
  } catch (const pluss::Error& e) {
    std::cout << "matmul: " << e.message() << "\n";
  }
  return 0;
}
