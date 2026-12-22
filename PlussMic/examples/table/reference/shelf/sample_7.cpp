#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto scores = Shelf(pluss::make_series({10.0, 20.0, 30.0, 40.0, 50.0}));
  Shelf bad;
  try {
    auto out3 = bad.sample(8, 3, true);
  } catch (const pluss::Error& e) {
    std::cout << "sample: " << e.message() << "\n";
  }
  return 0;
}
