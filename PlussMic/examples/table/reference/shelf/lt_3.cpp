#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto values = Shelf(pluss::make_series({2.0, 10.0, 21.0}));

  auto lexicographic = values.lt("9");
  auto numeric = values.lt(9.0);
  std::cout << lexicographic << "\n" << numeric;
  return 0;
}
