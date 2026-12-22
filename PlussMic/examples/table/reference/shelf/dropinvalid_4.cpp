#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto x = Shelf(pluss::make_series({1.0, 2.0, 3.0, 4.0, 5.0, 6.0}));
  Shelf bad;
  try {
    auto out = bad.dropinvalid();
  } catch (const pluss::Error& e) {
    std::cout << "dropinvalid: " << e.message() << "\n";
  }
  return 0;
}
