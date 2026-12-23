#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto amounts = Shelf(pluss::make_series({1.5, 2.5}));
  Shelf bad;
  try {
    std::cout << bad.cast().note();
  } catch (const pluss::Error& e) {
    std::cout << "note: " << e.message() << "\n";
  }
  return 0;
}
