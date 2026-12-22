#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto flat = Shelf(pluss::make_series({5.0, 5.0, 5.0, 5.0}));
  Shelf bad;
  try {
    auto out2 = bad.kurtosis();
  } catch (const pluss::Error& e) {
    std::cout << "kurtosis: " << e.message() << "\n";
  }
  return 0;
}
