#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto values = Shelf(pluss::make_series({2.0, 4.0, 6.0, 8.0}));
  auto out2 = values.std(false);
  std::cout << out2.to_dbl();
  return 0;
}
