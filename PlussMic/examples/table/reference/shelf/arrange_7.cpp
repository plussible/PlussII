#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto ties = Shelf(pluss::make_series({30.0, 20.0, 10.0, 20.0}));
  Shelf bad;
  try {
    auto out6 = bad.arrange();
  } catch (const pluss::Error& e) {
    std::cout << "arrange: " << e.message() << "\n";
  }
  return 0;
}
