#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto first = Shelf(pluss::make_series({10.0, 20.0}));
  auto second = Shelf(pluss::make_series({30.0, 40.0}));
  Shelf bad;
  try {
    auto out = bad.append(second);
  } catch (const pluss::Error& e) {
    std::cout << "append: " << e.message() << "\n";
  }
  return 0;
}
