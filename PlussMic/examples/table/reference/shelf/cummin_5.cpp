#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto scores = Shelf(pluss::make_series({30.0, 10.0, 50.0, 5.0}));
  Shelf bad;
  try {
    auto out = bad.cummin();
  } catch (const pluss::Error& e) {
    std::cout << "cummin: " << e.message() << "\n";
  }
  return 0;
}
