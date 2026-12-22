#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto tied = Shelf(pluss::make_series({10.0, 10.0, 30.0}));
  Shelf bad;
  try {
    auto out3 = bad.csmin();
  } catch (const pluss::Error& e) {
    std::cout << "csmin: " << e.message() << "\n";
  }
  return 0;
}
