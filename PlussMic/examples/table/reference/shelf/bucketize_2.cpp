#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto scores = Shelf(pluss::make_series({10.0, 20.0, 30.0, 40.0, 50.0}));
  auto out2 = scores.bucketize({0.0, 20.0, 40.0, 60.0}, {10, 20, 30}, true, true);
  std::cout << out2; std::cout << "\n";
  return 0;
}
