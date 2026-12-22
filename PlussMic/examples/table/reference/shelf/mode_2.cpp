#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto tied = Shelf(pluss::make_series({10.0, 20.0, 10.0, 20.0, 30.0}));
  auto out2 = tied.mode();
  std::cout << out2; std::cout << "\n";
  return 0;
}
