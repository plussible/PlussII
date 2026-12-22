#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto plain = Shelf(pluss::make_series({1.0, 2.0, 3.0}));
  Shelf bad;
  try {
    auto out2 = bad.dropnull();
  } catch (const pluss::Error& e) {
    std::cout << "dropnull: " << e.message() << "\n";
  }
  return 0;
}
