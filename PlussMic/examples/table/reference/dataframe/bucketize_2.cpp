#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto readings2 = DataFrame({
      {"amount", Shelf(pluss::make_series({0.0, 10.0, 20.0, 30.0}))},
  });

  auto bucketed2 = readings2.bucketize(
      {0.0, 10.0, 20.0, 30.0, 40.0}, {100, 200, 300, 400},
      /*right=*/false);
  std::cout << bucketed2; std::cout << "\n";
  return 0;
}
