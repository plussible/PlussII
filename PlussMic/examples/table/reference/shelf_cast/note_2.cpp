#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto lengths = Shelf(pluss::duration::nanos(std::vector<std::int64_t>{1500000000}, {1}));

  std::cout << lengths.cast().note();
  return 0;
}
