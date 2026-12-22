#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto scores = Shelf(pluss::make_series({10.0, 20.0, 30.0, 40.0}));
  Shelf bad;
  try {
    auto out = bad.clip(15.0, 35.0);
  } catch (const pluss::Error& e) {
    std::cout << "clip: " << e.message() << "\n";
  }
  return 0;
}
