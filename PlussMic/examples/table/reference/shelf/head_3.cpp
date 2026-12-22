#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto scores = Shelf(pluss::make_series({10.0, 20.0, 30.0}));
  Shelf bad;
  try {
    auto out2 = bad.head(100);
  } catch (const pluss::Error& e) {
    std::cout << "head: " << e.message() << "\n";
  }
  return 0;
}
