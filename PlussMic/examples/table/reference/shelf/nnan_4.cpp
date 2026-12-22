#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto x = Shelf(pluss::make_series(std::vector<std::int64_t>{1, 2, 3, 4, 5, 6}));
  Shelf bad;
  try {
    auto n = bad.nnan();
  } catch (const pluss::Error& e) {
    std::cout << "nnan: " << e.message() << "\n";
  }
  return 0;
}
