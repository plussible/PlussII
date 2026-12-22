#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto scores = Shelf(pluss::make_series({30.0, 10.0, 50.0, 20.0, 40.0}));
  try {
    auto out = scores.bottom(-1);
    std::cout << out << "\n";
  } catch (const pluss::Error& e) {
    std::cout << e.message() << "\n";
  }
  return 0;
}
