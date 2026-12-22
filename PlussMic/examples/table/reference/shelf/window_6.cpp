#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto values = Shelf(pluss::make_series({10.0, 20.0, 30.0, 40.0, 50.0}));
  Shelf bad;
  try {
    auto out = bad.window(3, ShelfWindowOp::RollingSum);
  } catch (const pluss::Error& e) {
    std::cout << "window: " << e.message() << "\n";
  }
  return 0;
}
