#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto with_outlier = Shelf(pluss::make_series({-5.0, 10.0, 70.0}));
  auto out3 = with_outlier.bucketize({0.0, 20.0, 40.0, 60.0});
  std::cout << out3; std::cout << "\n";
  return 0;
}
