#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto scores = Shelf(pluss::make_series({30.0, 10.0, 50.0, 20.0}));
  auto out2 = scores.arrange(false);
  std::cout << out2; std::cout << "\n";
  return 0;
}
