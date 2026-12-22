#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto balance = Shelf(pluss::make_series({100.0, 250.5, 75.25}));
  Shelf bad;
  try {
    auto still_unnamed = bad.unname();
  } catch (const pluss::Error& e) {
    std::cout << "unname: " << e.message() << "\n";
  }
  return 0;
}
