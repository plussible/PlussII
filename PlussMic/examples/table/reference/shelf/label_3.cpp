#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto scores = Shelf(pluss::make_series({10.0, 20.0, 30.0}));
  Shelf bad;
  try {
    auto labels = bad.label().values();
  } catch (const pluss::Error& e) {
    std::cout << "label: " << e.message() << "\n";
  }
  return 0;
}
