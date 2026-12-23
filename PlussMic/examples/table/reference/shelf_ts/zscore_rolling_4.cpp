#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto values = Shelf(pluss::make_series({10.0, 20.0, 30.0, 40.0, 50.0}));
  Shelf bad;
  try {
    auto out = bad.ts().zscore_rolling(3);
  } catch (const pluss::Error& e) {
    std::cout << "zscore_rolling: " << e.message() << "\n";
  }
  return 0;
}
