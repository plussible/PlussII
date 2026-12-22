#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto ties = Shelf(pluss::make_series({30.0, 20.0, 10.0, 20.0}));
  auto out6 = ties.arrange();
  std::cout << out6; std::cout << "\n";
  return 0;
}
