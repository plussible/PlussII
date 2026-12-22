#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto x = Shelf(pluss::make_series(std::vector<std::int64_t>{1, 2, 3, 4, 5, 6}));
  Shelf bad;
  try {
    auto out = bad.fillinvalid(0.0);
  } catch (const pluss::Error& e) {
    std::cout << "fillinvalid: " << e.message() << "\n";
  }
  return 0;
}
