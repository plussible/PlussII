#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto load = Shelf(pluss::make_series({10.0, 20.0, 15.0, 30.0}));
  Shelf bad;
  try {
    auto out = bad.ts().rolling(2);
  } catch (const pluss::Error& e) {
    std::cout << "rolling: " << e.message() << "\n";
  }
  return 0;
}
