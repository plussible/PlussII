#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto tied = Shelf(pluss::make_series({10.0, 20.0, 10.0, 20.0, 30.0}));
  Shelf bad;
  try {
    auto out2 = bad.mode();
  } catch (const pluss::Error& e) {
    std::cout << "mode: " << e.message() << "\n";
  }
  return 0;
}
