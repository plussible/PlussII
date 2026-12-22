#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto readings = DataFrame({
      {"amount", Shelf(pluss::make_series({5.0, 15.0, 25.0, 35.0, 45.0, 100.0}))},
  });
  std::cout << readings; std::cout << "\n";
  auto bucketed = readings.bucketize({0.0, 10.0, 20.0, 30.0, 40.0, 50.0});
  std::cout << bucketed; std::cout << "\n";
  return 0;
}
