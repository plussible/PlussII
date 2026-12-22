#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto s = Shelf(pluss::make_series({4.0, 1.0, 3.0}));
  std::cout << s << "\n";
  std::cout << s.rtruediv(12.0) << "\n";
  std::cout << s.rtruediv(1.0) << "\n";
  return 0;
}
